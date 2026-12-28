/* Opt-in M11 regression for DM2 DOS NEW/RESUME and non-DOS save boundaries. */

#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_wall_ornament.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_input_pc34_compat.h"
#include "dm2_v1_sound.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_inventory_panel.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_actuator_event_pc34_compat.h"
#include "dm2_v1_game.h"
#include "dm2_v1_gfx_main_pc34_compat.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v2_live_scene.h"
#include "dm2_v2_door_material_rgba.h"
#include "dm2_v2_wall_material_rgba.h"
#include "dm2_v2_live_wall_batch.h"
#include "dm2_v2_scene_wall_bindings.h"
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
#include "dm2_v2_gpu_door_material.h"
#include "dm2_v2_gpu_live_creatures.h"
#include "dm2_v2_live_door_batch.h"
#include "dm2_v2_gpu_wall_material.h"
#include "dm2_v2_gpu_wall_panel.h"
#include "dm2_v2_gpu_panel_readback.h"
#include "dm2_v2_gpu_wall_composite_check.h"
#include <SDL3/SDL.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int dos_squad_icons_match_source(
    DM2_V1_BootProfile *profile,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT]);

static int dos_sleep_squad_overlay_matches_source(
    M11_GameViewState *view, uint8_t *framebuffer)
{
    static uint8_t awake[M11_FB_WIDTH * M11_FB_HEIGHT];
    DM2_V1_BootProfile *boot = (DM2_V1_BootProfile *)view->dm2BootProfile;
    DM2_V1_BootExpandedRectReceipt panel;
    DM2_V1_InterfaceRect group;
    DM2_V1_InterfacePalette palette;
    DM2_V1_HudPartyState party;
    int masked_changed = 0, unmasked_preserved = 0, ok = 1;
    if (!boot || dm2_v1_runtime_is_sleeping() ||
        !dm2_v1_boot_query_expanded_rect_receipt(boot, 47u, &panel) ||
        !panel.valid || !dm2_v1_boot_query_scale_rect(
            boot, 11u, 10000, 10000, &group) ||
        !dm2_v1_boot_interface_palette(boot, &palette)) return 0;
    int x0 = panel.rect.x / 2, y0 = panel.rect.y / 2;
    if (x0 < 0 || y0 < 0 || panel.rect.w <= 0 || panel.rect.h <= 0 ||
        x0 + panel.rect.w > M11_FB_WIDTH ||
        y0 + panel.rect.h > M11_FB_HEIGHT) return 0;
    memcpy(awake, framebuffer, sizeof(awake));
    dm2_v1_runtime_set_sleeping(1);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dm2_v1_runtime_is_sleeping() || !view->dm2LastRuntimeFrameAccepted)
        ok = 0;
    for (int y = y0; y < y0 + panel.rect.h; ++y) {
        for (int x = x0; x < x0 + panel.rect.w; ++x) {
            int initial_phase = ((y0 - group.y) ^
                ((y0 - group.y) * group.w + x0 - group.x)) & 1;
            int offset = y * M11_FB_WIDTH + x;
            if (((initial_phase + x - x0 + y - y0) & 1) == 0) {
                if (framebuffer[offset] != palette.palette16[0]) ok = 0;
                if (awake[offset] != palette.palette16[0]) ++masked_changed;
            } else if (framebuffer[offset] == awake[offset] &&
                       awake[offset] != palette.palette16[0]) {
                ++unmasked_preserved;
            }
        }
    }
    /* SKWINDOS/dm2byh.cpp:1048-1109 checks the spell and leader icons
     * while sleeping. Sample their exposed pixels outside expanded RECT_47;
     * later right-panel passes can repaint other parts of those rectangles. */
    if (!dm2_v1_runtime_last_hud_party_state(&party) ||
        !party.dos_squad_route_valid || !party.dos_sleeping)
        ok = 0;
    else for (int slot = 0; slot < party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &party.champions[slot];
        int relative;
        if (!hero->occupied || !hero->current_hp_source_bound ||
            hero->current_hp <= 0 || !hero->dos_party_position_source_bound ||
            hero->dos_party_position > 3u) continue;
        relative = (hero->dos_party_position + 4 -
            party.dos_party_direction) & 3;
        for (int kind = 0; kind < 2; ++kind) {
            DM2_V1_InterfaceRect rect;
            int width = kind == 0 ? 18 : 19;
            int height = kind == 0 ? 13 : 19;
            int icon_masked = 0, icon_preserved = 0;
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(boot,
                    (uint16_t)((kind == 0 ? 0x57 : 0x53) + relative),
                    width, height, &rect) ||
                rect.x < 0 || rect.y < 0 ||
                rect.x + width > M11_FB_WIDTH ||
                rect.y + height > M11_FB_HEIGHT) {
                ok = 0;
                continue;
            }
            for (int y = rect.y; y < rect.y + height; ++y)
                for (int x = rect.x; x < rect.x + width; ++x) {
                    int phase = ((rect.y - group.y) ^
                        ((rect.y - group.y) * group.w +
                         rect.x - group.x)) & 1;
                    int offset = y * M11_FB_WIDTH + x;
                    int icon_check =
                        ((phase + x - rect.x + y - rect.y) & 1) == 0;
                    if (x >= x0 && x < x0 + panel.rect.w &&
                        y >= y0 && y < y0 + panel.rect.h) continue;
                    if (icon_check && awake[offset] != palette.palette16[0] &&
                        framebuffer[offset] == palette.palette16[0]) {
                        ++icon_masked;
                    } else if (!icon_check &&
                               framebuffer[offset] == awake[offset] &&
                               awake[offset] != palette.palette16[0]) {
                        ++icon_preserved;
                    }
                }
            if (icon_masked <= 5 || icon_preserved <= 5) ok = 0;
        }
    }
    dm2_v1_runtime_set_sleeping(0);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    return ok && masked_changed > 20 && unmasked_preserved > 20 &&
        !dm2_v1_runtime_is_sleeping();
}

static int dos_sleep_wake_pointer_route(M11_GameViewState *view,
                                       uint8_t *framebuffer)
{
    if (!view || dm2_v1_runtime_is_sleeping() ||
        M11_GameView_HandleInput(view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW || !view->inventoryPanelActive ||
        M11_GameView_HandlePointerButton(
            view, 190, 48, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || view->inventoryPanelActive ||
        !dm2_v1_runtime_is_sleeping()) return 0;
    (void)M11_GameView_HandlePointerButtonRelease(
        view, 190, 48, DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        M11_GameView_HandlePointerButton(
            view, 100, 100, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || dm2_v1_runtime_is_sleeping()) return 0;
    (void)M11_GameView_HandlePointerButtonRelease(
        view, 100, 100, DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted || view->inventoryPanelActive ||
        dm2_v1_runtime_is_sleeping()) return 0;
    {
        int opened = M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE);
        if (opened != M11_GAME_INPUT_REDRAW || !view->inventoryPanelActive) {
            fprintf(stderr, "second CHARSHEET open: %d active=%d\n",
                    opened, view->inventoryPanelActive);
            return 0;
        }
    }
    {
        int slept = M11_GameView_HandlePointerButton(
            view, 190, 48, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (slept != M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_is_sleeping()) {
            fprintf(stderr, "second sleep click: %d sleeping=%d\n",
                    slept, dm2_v1_runtime_is_sleeping());
            return 0;
        }
    }
    (void)M11_GameView_HandlePointerButtonRelease(
        view, 190, 48, DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    /* DOS sleep-view table row 8 admits a right-button wake on the
     * whole 320x200 page, including outside the dungeon aperture. */
    {
        int woke = M11_GameView_HandlePointerButton(
            view, 300, 190, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        if (woke != M11_GAME_INPUT_REDRAW || dm2_v1_runtime_is_sleeping()) {
            fprintf(stderr, "right wake click: %d sleeping=%d\n",
                    woke, dm2_v1_runtime_is_sleeping());
            return 0;
        }
    }
    (void)M11_GameView_HandlePointerButtonRelease(
        view, 300, 190, DM1_V1_MOUSE_MASK_RIGHT_PC34);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    return view->dm2LastRuntimeFrameAccepted &&
           !view->inventoryPanelActive && !dm2_v1_runtime_is_sleeping();
}

static int file_readable(const char *path)
{
    FILE *file;
    if (!path || !path[0] || !(file = fopen(path, "rb"))) return 0;
    fclose(file);
    return 1;
}

static uint32_t dos_teleporter_test_rand24(void *user)
{
    (void)user;
    return 0u;
}

static int dos_teleporter_test_randbit(void *user)
{
    (void)user;
    return 0;
}

/* Authenticated WALL_GFX images and DOS action table. The D1 front ornament
 * follows SKWINDOS/dm2byf.cpp:3798-3806 and dm2bya.cpp:3494-3520. */
static int dos_wall_ornament_local_palette_light_check(
    DM2_V1_BootProfile *boot, int graphicsset, uint8_t wall_gfx,
    unsigned distance)
{
    uint8_t frames[2][DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint8_t base_palette[16], base_map[256], lit_palette[256];
    DM2_V1_ViewportState viewport;
    DM2_V1_WallOrnamentRenderPlan plan;
    DM2_V1_WallOrnamentReceipt material;
    DM2_V1_GdatEntryQueryReceipt custom_light;
    DM2_V1_CLightM11Receipt light_receipt;
    DM2_V1_InterfaceActionTable table;
    const DM2_V1_AssetLoader *loader;
    const uint8_t *raw7 = NULL;
    size_t raw7_size = 0u;
    uint32_t palette_hash = 0u;
    int has_custom, palette_count;
    int checked = 0, changed = 0;

    if (!boot || distance < 1u || distance > 4u ||
        !(loader = dm2_v1_boot_asset_loader(boot)) ||
        !dm2_v1_boot_interface_action_table(boot, &table) ||
        !dm2_v1_wall_ornament_material_receipt(
            loader, wall_gfx, 1u, &material) ||
        !dm2_v1_asset_load_image_local_palette(loader,
            DM2_GDAT_CATEGORY_WALL_GFX, wall_gfx, 1u,
            base_palette, &palette_hash) || !palette_hash) return 0;
    palette_count = material.decoded_format == DM2_IMG_FMT_IMG9 ? 256 : 16;
    if (wall_gfx == 91u && palette_count != 256) return 0;
    if (wall_gfx == 5u && material.decoded_format != DM2_IMG_FMT_IMG3)
        return 0;
    has_custom = dm2_v1_query_gdat_entry_if_loadable(loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, graphicsset,
        DM2_GDAT_ENTRY_TYPE_RAW7, (int)distance, &custom_light);
    if (has_custom != (graphicsset == 5)) return 0;
    if (has_custom) {
        raw7 = dm2_v1_asset_load_typed_sized(loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, graphicsset,
            DM2_GDAT_ENTRY_TYPE_RAW7, (int)distance, &raw7_size);
        if (!raw7 || raw7_size != 256u) return 0;
    }
    for (int color = 0; color < palette_count; ++color) {
        uint8_t source_color = palette_count == 256 ?
            (uint8_t)color : base_palette[color];
        base_map[color] = has_custom ? raw7[source_color] : source_color;
        lit_palette[color] = base_map[color];
    }
    {
        static const uint8_t distance_light[5] = {0u, 0u, 12u, 28u, 46u};
        unsigned base_darkness = has_custom ? 0u : distance_light[distance];
        unsigned darkness = has_custom ? 10u :
            64u - (((64u - distance_light[distance]) * 54u) >> 6);
        if (!dm2_v1_interface_action_table_remap_palette(
            &table, base_map, (uint32_t)palette_count,
            (uint8_t)base_darkness, (int16_t)material.colorkey, -1)) return 0;
        if (!dm2_v1_interface_action_table_remap_palette(
            &table, lit_palette, (uint32_t)palette_count, (uint8_t)darkness,
            (int16_t)material.colorkey, -1)) return 0;
    }
    for (int light = 0; light <= 1; ++light) {
        uint8_t *frame = frames[light];
        memset(frame, 0x5a, sizeof(frames[0]));
        memset(&plan, 0, sizeof(plan));
        dm2_v1_viewport_init(&viewport, frame, DM2_VP_WIDTH);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, graphicsset,
            0x57414c4cu, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, loader);
        viewport.asset_profile = boot;
        viewport.squares[DM2_SQ_D1C].square_type = DM2_SQUARE_WALL;
        viewport.squares[DM2_SQ_D1C].wall_ornate_gfx_index = wall_gfx;
        plan.valid = 1;
        plan.ornament_count = 1;
        plan.ornaments[0].view_square = DM2_SQ_D1C;
        plan.ornaments[0].light_distance = (uint8_t)distance;
        plan.ornaments[0].gdat_index =
            dm2_v1_viewport_wall_gfx_map_chip_graphic_index(wall_gfx);
        plan.ornaments[0].image_field = 1u;
        plan.ornaments[0].colorkey = material.colorkey;
        plan.ornaments[0].dst_rect = (DM2_V1_ViewportRect){16, 16, 48, 48};
        plan.ornaments[0].src_rect = (DM2_V1_ViewportRect){
            0, 0, material.decoded_width, material.decoded_height};
        dm2_v1_viewport_set_gdat_wall_ornament_material_plan(&viewport, &plan);
        memset(&light_receipt, 0, sizeof(light_receipt));
        light_receipt.valid = 1;
        light_receipt.graphicsset = (uint8_t)graphicsset;
        light_receipt.light_level = (uint8_t)light;
        light_receipt.scene_control_hash = 0x57414c4cu;
        light_receipt.source_state_hash = 1u;
        light_receipt.receipt_hash = (uint32_t)light + 1u;
        dm2_v1_viewport_set_c_light_receipt(&viewport, &light_receipt);
        dm2_v1_render_wall_ornaments(&viewport);
        if (viewport.blocked_material_mask != 0u ||
            viewport.asset_wall_ornament_drawn_count != 1) {
            fprintf(stderr, "wall palette draw failed: light=%d blocked=%u drawn=%d\n",
                    light, viewport.blocked_material_mask,
                    viewport.asset_wall_ornament_drawn_count);
            return 0;
        }
    }
    for (int y = 16; y < 64; ++y)
        for (int x = 16; x < 64; ++x) {
            size_t pos = (size_t)y * DM2_VP_WIDTH + (size_t)x;
            uint8_t before = frames[0][pos], after = frames[1][pos];
            int matched = 0;
            if (before == 0x5au && after == 0x5au) continue;
            for (int color = 0; color < palette_count; ++color)
                if (before == base_map[color] &&
                    after == lit_palette[color]) matched = 1;
            if (!matched) {
                fprintf(stderr, "wall palette pixel failed: before=%u after=%u\n",
                        before, after);
                return 0;
            }
            ++checked;
            changed += before != after;
        }
    return checked > 100 && changed > 0 &&
        frames[0][0] == 0x5au && frames[1][0] == 0x5au;
}

/* Authenticated DOS effect image and dt07 table, with a controlled c_light
 * receipt. SKWINDOS/dm2bya.cpp:3476-3491,3720-3724 remaps the image-local
 * palette before the effect blit; compare the two actual framebuffer draws. */
static int dos_teleporter_local_palette_light_check(DM2_V1_BootProfile *boot)
{
    uint8_t frames[2][DM2_GFX_BACKBUFFER_W * DM2_GFX_BACKBUFFER_H];
    uint8_t base_palette[16], lit_palette[16];
    DM2_V1_ViewportState viewport;
    DM2_V1_CLightM11Receipt receipt;
    DM2_V1_InterfaceActionTable table;
    DM2_V1_ViewportTeleporterTilePlan plan;
    const DM2_V1_AssetLoader *loader;
    uint32_t palette_hash = 0u;
    int changed = 0, checked = 0;

    if (!boot || !(loader = dm2_v1_boot_asset_loader(boot)) ||
        !dm2_v1_boot_interface_action_table(boot, &table) ||
        !dm2_v1_asset_load_image_local_palette(loader,
            DM2_GDAT_CATEGORY_TELEPORTERS, 0u, 0x14u,
            base_palette, &palette_hash) || !palette_hash)
        return 0;
    memcpy(lit_palette, base_palette, sizeof(lit_palette));
    if (!dm2_v1_interface_action_table_remap_palette(
            &table, lit_palette, 16u, 50u, 0, -1)) return 0;
    for (int light = 0; light <= 5; light += 5) {
        uint8_t *frame = frames[light == 0 ? 0 : 1];
        memset(frame, 0x5a, sizeof(frames[0]));
        dm2_v1_viewport_init(&viewport, frame, DM2_GFX_BACKBUFFER_W);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1,
            0x54454c50u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, loader);
        viewport.asset_profile = boot;
        viewport.source_rand24 = dos_teleporter_test_rand24;
        viewport.source_randbit = dos_teleporter_test_randbit;
        dm2_v1_viewport_set_render_dungeon_backbuffer_only(&viewport, 1);
        viewport.squares[DM2_SQ_D0C].square_type = DM2_SQUARE_TELEPORTER;
        memset(&receipt, 0, sizeof(receipt));
        receipt.valid = 1;
        receipt.graphicsset = 1u;
        receipt.light_level = (uint8_t)light;
        receipt.scene_control_hash = 0x54454c50u;
        receipt.source_state_hash = 1u;
        receipt.receipt_hash = (uint32_t)light + 1u;
        dm2_v1_viewport_set_c_light_receipt(&viewport, &receipt);
        dm2_v1_render_teleporter_fields(&viewport);
        if (viewport.source_teleporter_effect_drawn_count != 1 ||
            !viewport.last_source_teleporter_tile_plan.valid) return 0;
        plan = viewport.last_source_teleporter_tile_plan;
    }
    for (int y = plan.destination.y;
         y < plan.destination.y + plan.destination.h; ++y) {
        for (int x = plan.destination.x;
             x < plan.destination.x + plan.destination.w; ++x) {
            size_t pos = (size_t)y * DM2_GFX_BACKBUFFER_W + (size_t)x;
            uint8_t before = frames[0][pos], after = frames[1][pos];
            int matched = 0;
            if (before == 0x5au && after == 0x5au) continue;
            for (int i = 0; i < 16; ++i)
                if (before == base_palette[i] && after == lit_palette[i])
                    matched = 1;
            if (!matched) return 0;
            ++checked;
            changed += before != after;
        }
    }
    return checked > 100 && changed > 0 &&
        frames[0][0] == 0x5au && frames[1][0] == 0x5au;
}

static int dos_outdoor_map41_frame_check(
    M11_GameViewState *view, uint8_t framebuffer[M11_FB_BYTES])
{
    DM2_V1_ViewportM11FrameReceipt frame;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    if (!view) return 0;
    /* Retail map 41 is outdoors; (6,23,N) sees no active tile-class-5
     * effect. Its GDAT sky/ground planes own the viewport base. */
    dm2_v1_runtime_set_position(41, 6, 23, 0);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&frame, 0, sizeof(frame));
    memset(&ownership, 0, sizeof(ownership));
    return view->dm2LastRuntimeFrameAccepted &&
        dm2_v1_runtime_last_m11_frame_receipt(&frame) && frame.valid &&
        dm2_v1_runtime_last_frame_ownership(&ownership) &&
        ownership.valid && ownership.is_outdoor &&
        ownership.outdoor_gdat_frame_valid &&
        ownership.outdoor_sky_gdat_blits > 0 &&
        ownership.outdoor_ground_gdat_blits > 0 &&
        ownership.gdat_material_palette_floor_ceiling_consumed == 0 &&
        ownership.blocked_material_draws == 0 &&
        ownership.total_runtime_fallback_draws == 0 &&
        !frame.teleporter_material_plan_required;
}

/* A no-tick transition comparison separates old host pixels from the next
 * source scene. It does not identify the user's later photographed pose. */
static int dos_new_game_framebuffer_reuse_check(M11_GameViewState *view)
{
    static uint8_t reused[M11_FB_BYTES];
    static uint8_t fresh[M11_FB_BYTES];
    int differing = 0;
    if (!view) return 0;
    dm2_v1_runtime_set_position(0, 1, 5, 0);
    view->dm2State.party_x = 1;
    view->dm2State.party_y = 5;
    view->dm2State.party_dir = 0;
    memset(reused, 0xa5, sizeof(reused));
    M11_GameView_Draw(view, reused, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted) return 0;
    dm2_v1_runtime_set_position(0, 1, 4, 0);
    view->dm2State.party_x = 1;
    view->dm2State.party_y = 4;
    view->dm2State.party_dir = 0;
    M11_GameView_Draw(view, reused, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted) return 0;
    memset(fresh, 0, sizeof(fresh));
    M11_GameView_Draw(view, fresh, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted) return 0;
    for (size_t i = 0; i < sizeof(reused); ++i)
        if (reused[i] != fresh[i]) ++differing;
    if (differing != 0) {
        fprintf(stderr, "New Game corridor reused/cleared difference=%d\n",
                differing);
        return 0;
    }
    {
        static const int poses[2][4] = {{3, 18, 7, 1}, {20, 8, 5, 0}};
        for (int p = 0; p < 2; ++p) {
            int map = poses[p][0], x = poses[p][1];
            int y = poses[p][2], dir = poses[p][3];
            dm2_v1_runtime_set_position(map, x, y, dir);
            view->dm2State.party_x = x;
            view->dm2State.party_y = y;
            view->dm2State.party_dir = dir;
            M11_GameView_Draw(view, reused, M11_FB_WIDTH, M11_FB_HEIGHT);
            if (!view->dm2LastRuntimeFrameAccepted) return 0;
            memset(fresh, 0, sizeof(fresh));
            M11_GameView_Draw(view, fresh, M11_FB_WIDTH, M11_FB_HEIGHT);
            if (!view->dm2LastRuntimeFrameAccepted) return 0;
            differing = 0;
            for (size_t i = 0; i < sizeof(reused); ++i)
                if (reused[i] != fresh[i]) ++differing;
            if (differing != 0) {
                fprintf(stderr,
                        "New Game map-%d reused/cleared difference=%d\n",
                        map, differing);
                return 0;
            }
        }
    }
    puts("PASS: three New Game scene changes ignore prior framebuffer pixels");
    return 1;
}

static int dos_push_pull_two_cell_membership(
    const DM2_V1_DungeonData *dungeon, int map,
    int from_x, int from_y, int to_x, int to_y,
    uint8_t membership[8192], int *out_count);

static int dos_new_game_failed_lift_check(M11_GameViewState *view,
                                          uint8_t *framebuffer)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    static const int pointer_x[6] = {10, 210, 210, 160, 100, 100};
    static const int pointer_y[6] = {10, 100, 120, 120, 120, 100};
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view->dm2BootProfile;
    DM2_V1_DungeonData *dungeon = profile ?
        (DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    DM2_V1_BootExpandedRectReceipt scene;
    DM2_V1_RuntimeViewportClickReceipt hit;
    DM2_V1_RuntimeCreatureRecordReceipt body;
    const DM2_AIDefinition *ai;
    int16_t handle = DM2_V1_RECORD_HANDLE_NULL;
    uint8_t chain_before[8192], chain_after[8192];
    int chain_count_before = 0, chain_count_after = 0;
    int source_contains = 0, destination_contains = 0;
    if (!dungeon || !dm2_v1_runtime_query_creature_at(
            20, 8, 4, &handle) || (uint16_t)handle != 0x1080u ||
        !dm2_v1_runtime_creature_record_receipt(handle, &body) ||
        body.creature_type != 7u ||
        !(ai = dm2_v1_creature_ai_spec(body.creature_type)) ||
        ai->Weight != 95u || !(ai->w0AIFlags & 1u) ||
        !dm2_v1_runtime_tile_chain_mirrors_complete(
            20, 8, 4, handle, &source_contains) || !source_contains ||
        !dm2_v1_runtime_tile_chain_mirrors_complete(
            20, 8, 5, handle, &destination_contains) ||
        destination_contains ||
        !dos_push_pull_two_cell_membership(
            dungeon, 20, 8, 4, 8, 5, chain_before,
            &chain_count_before) ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            profile, 7u, &scene) || !scene.valid) return 0;
    for (int dir = 0; dir < 4; ++dir) {
        int party_x = 8 - dx[dir], party_y = 4 - dy[dir];
        int center_x = -1, center_y = -1;
        int pose_map = -1, pose_x = -1, pose_y = -1, pose_dir = -1;
        DM2_V2_LiveScene live_scene;
        dm2_v1_runtime_set_position(20, party_x, party_y, dir);
        if (!dm2_v1_runtime_get_party_pose(&pose_map, &pose_x,
                                            &pose_y, &pose_dir) ||
            pose_map != 20 || pose_x != party_x || pose_y != party_y ||
            pose_dir != dir) return 0;
        if (!dm2_v2_live_scene_capture(profile, &live_scene) ||
            live_scene.cells.map != 20 ||
            live_scene.cells.party_x != party_x ||
            live_scene.cells.party_y != party_y ||
            live_scene.cells.party_dir != dir ||
            live_scene.cells.cells[4].map_x != party_x ||
            live_scene.cells.cells[4].map_y != party_y ||
            live_scene.mesh.source_hash != live_scene.cells.source_hash ||
            live_scene.doors.source_hash != live_scene.cells.source_hash ||
            live_scene.viewport_rect.x != scene.rect.x ||
            live_scene.viewport_rect.y != scene.rect.y ||
            live_scene.viewport_rect.w != scene.rect.w ||
            live_scene.viewport_rect.h != scene.rect.h ||
            live_scene.viewport_rect.x != 0 ||
            live_scene.viewport_rect.y != 40 ||
            live_scene.viewport_raw4_hash != scene.raw4_hash ||
            live_scene.viewport_receipt_hash != scene.receipt_hash)
            return 0;
        view->dm2State.party_x = party_x;
        view->dm2State.party_y = party_y;
        view->dm2State.party_dir = dir;
        memset(framebuffer, 0, M11_FB_BYTES);
        M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!view->dm2LastRuntimeFrameAccepted) continue;
        for (int y = 0; y < M11_FB_HEIGHT && center_x < 0; ++y) {
            for (int x = 0; x < M11_FB_WIDTH; ++x) {
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 5 &&
                    hit.view_slot == 3 && hit.map_x == 8 &&
                    hit.map_y == 4 && hit.orientation == 0) {
                    center_x = x;
                    center_y = y;
                    break;
                }
            }
        }
        if (center_x < 0 || M11_GameView_HandlePointerButton(
                view, center_x, center_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW || !dm2_v1_runtime_push_pull_active())
            continue;
        for (int arrow = 0; arrow < 6; ++arrow) {
            (void)M11_GameView_HandlePointerMove(
                view, scene.rect.x + pointer_x[arrow],
                scene.rect.y + pointer_y[arrow]);
            if (dm2_v1_runtime_push_pull_selected_arrow() != arrow)
                continue;
            DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
            DM2_V1_InterfaceRect arrow_rect;
            int16_t body_after = DM2_V1_RECORD_HANDLE_NULL;
            uint32_t seed_before = 0, seed_after = 0;
            if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
                !dm2_v1_runtime_get_source_rng_seed(&seed_before) ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, (uint16_t)(40 + arrow), 29, 23,
                    &arrow_rect) || arrow_rect.w <= 0 || arrow_rect.h <= 0)
                return 0;
            int click = M11_GameView_HandlePointerButton(
                view, arrow_rect.x + arrow_rect.w / 2,
                arrow_rect.y + arrow_rect.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34);
            if (dir != 0 || arrow != 2 || party_x != 8 || party_y != 5 ||
                click != M11_GAME_INPUT_REDRAW ||
                !dm2_v1_runtime_query_creature_at(20, 8, 4, &body_after) ||
                body_after != handle ||
                dm2_v1_runtime_get_party_x() != 8 ||
                dm2_v1_runtime_get_party_y() != 5 ||
                dm2_v1_runtime_get_party_dir() != 0 ||
                dm2_v1_runtime_push_pull_active() ||
                !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
                hero_before.cur_stamina - hero_after.cur_stamina != 5 ||
                !dm2_v1_runtime_get_source_rng_seed(&seed_after) ||
                seed_after == seed_before ||
                !dm2_v1_runtime_tile_chain_mirrors_complete(
                    20, 8, 4, handle, &source_contains) ||
                !source_contains ||
                !dm2_v1_runtime_tile_chain_mirrors_complete(
                    20, 8, 5, handle, &destination_contains) ||
                destination_contains ||
                !dos_push_pull_two_cell_membership(
                    dungeon, 20, 8, 4, 8, 5, chain_after,
                    &chain_count_after) ||
                chain_count_after != chain_count_before ||
                memcmp(chain_before, chain_after,
                       sizeof(chain_before)) != 0)
                return 0;
            puts("PASS: authentic New Game weight-95 lift fails with body and party fixed, five stamina spent and RNG advanced");
            return 1;
        }
        dm2_v1_runtime_cancel_push_pull();
    }
    fputs("FAIL: mounted New Game failed-lift pose has no center arrow\n",
          stderr);
    return 0;
}

/* A mounted DOS door must reach the V2 presentation snapshot through the
 * committed runtime state query, not through an injected test callback. */
static int dos_new_game_v2_live_door_check(M11_GameViewState *view)
{
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view->dm2BootProfile;
    DM2_V1_DungeonData *dungeon = profile ?
        (DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    DM2_V1_GameState *game = profile ?
        (DM2_V1_GameState *)profile->dm2_state : NULL;
    const DM2_V1_AssetLoader *loader = profile ?
        dm2_v1_boot_asset_loader(profile) : NULL;
    int saved_map, saved_x, saved_y, saved_dir;
    if (!dungeon || !game || !dm2_v1_runtime_get_party_pose(
            &saved_map, &saved_x, &saved_y, &saved_dir)) return 0;
    for (int map = 0; map < dungeon->level_count; ++map)
        for (int y = 0; y < dungeon->level_heights[map]; ++y)
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                DM2_V2_LiveScene scene;
                int expected = dm2_v1_runtime_get_door_state(map, x, y);
                if (expected <= 0 || expected > 5) continue;
                dm2_v1_runtime_set_position(map, x, y, 0);
                game->current_level = map;
                view->dm2State.party_x = x;
                view->dm2State.party_y = y;
                view->dm2State.party_dir = 0;
                if (dm2_v2_live_scene_capture(profile, &scene)) {
                    for (int i = 0; i < scene.doors.count; ++i) {
                        const DM2_V2_SceneDoor *door = &scene.doors.doors[i];
                        int first = dm2_v1_dungeon_get_first_thing(
                            dungeon, map, x, y);
                        int handle = first < 0 ? -1 :
                            dm2_v1_dungeon_find_thing_of_type(dungeon,
                                (uint16_t)first, 0, 8);
                        int type = -1, index = -1, size = 0;
                        const uint8_t *record = handle < 0 ? NULL :
                            dm2_v1_dungeon_get_thing_record(dungeon,
                                (uint16_t)handle, &type, &index, &size);
                        DM2_V1_GdatEntryQueryReceipt expected_image;
                        uint16_t word2 = 0u;
                        if (record && size >= 4)
                            word2 = (uint16_t)((uint16_t)record[2] |
                                ((uint16_t)record[3] << 8));
                        (void)index;
                        if (door->source_x == x && door->source_y == y &&
                            door->state == expected &&
                            door->cell_index == 4u &&
                            !(scene.doors.unresolved_mask & (1u << 4)) &&
                            !(scene.doors.record_unresolved_mask & (1u << 4)) &&
                            !(scene.doors.gfx_unresolved_mask & (1u << 4)) &&
                            record && type == 0 && size >= 4 &&
                            door->record_source_bound &&
                            door->gfx_source_bound &&
                            door->source_record_handle == (uint16_t)handle &&
                            door->source_record_word2 == word2 &&
                            door->record_type == (word2 & 1u) &&
                            door->ornament_index == ((word2 >> 1) & 15u) &&
                            door->opening_dir == ((word2 >> 5) & 1u) &&
                            door->button == ((word2 >> 6) & 1u) &&
                            door->button_state == ((word2 >> 11) & 1u) &&
                            ((word2 & 1u) ? dungeon->map_use_door1[map] :
                                             dungeon->map_use_door0[map]) &&
                            door->door_gfx_index == (uint16_t)(
                                ((word2 & 1u) ? dungeon->map_door_set1[map] :
                                                 dungeon->map_door_set0[map]) &
                                0xffu) &&
                            loader && dm2_v1_query_gdat_entry_if_loadable(
                                loader, DM2_GDAT_CATEGORY_DOORS,
                                door->door_gfx_index,
                                DM2_GDAT_ENTRY_TYPE_IMAGE, 0,
                                &expected_image) &&
                            door->panel_image_source_bound &&
                            door->panel_image_field == 0u &&
                            !door->panel_image_fallback &&
                            door->panel_image_receipt_hash ==
                                expected_image.receipt_hash &&
                            !(scene.doors.panel_image_unresolved_mask &
                              (1u << 4))) {
                            DM2_V2_LiveScene unresolved;
                            int *slot_active = (word2 & 1u) ?
                                &dungeon->map_use_door1[map] :
                                &dungeon->map_use_door0[map];
                            int saved_active = *slot_active;
                            int missing_slot_reported = 0;
                            *slot_active = 0;
                            if (dm2_v2_live_scene_capture(profile,
                                                           &unresolved)) {
                                for (int j = 0; j < unresolved.doors.count;
                                     ++j) {
                                    const DM2_V2_SceneDoor *missing =
                                        &unresolved.doors.doors[j];
                                    if (missing->cell_index == 4u &&
                                        missing->record_source_bound &&
                                        !missing->gfx_source_bound &&
                                        (unresolved.doors.gfx_unresolved_mask &
                                         (1u << 4)))
                                        missing_slot_reported = 1;
                                }
                            }
                            *slot_active = saved_active;
                            if (!missing_slot_reported) return 0;
                            {
                                int *slot_index = (word2 & 1u) ?
                                    &dungeon->map_door_set1[map] :
                                    &dungeon->map_door_set0[map];
                                int saved_index = *slot_index;
                                int missing_index = -1;
                                int missing_image_reported = 0;
                                DM2_V1_GdatEntryQueryReceipt absent;
                                for (int candidate = 0; candidate <= 255;
                                     ++candidate) {
                                    if (!dm2_v1_query_gdat_entry_if_loadable(
                                            loader, DM2_GDAT_CATEGORY_DOORS,
                                            candidate,
                                            DM2_GDAT_ENTRY_TYPE_IMAGE, 0,
                                            &absent)) {
                                        missing_index = candidate;
                                        break;
                                    }
                                }
                                if (missing_index < 0) return 0;
                                *slot_index = missing_index;
                                if (dm2_v2_live_scene_capture(profile,
                                                               &unresolved)) {
                                    for (int j = 0; j < unresolved.doors.count;
                                         ++j) {
                                        const DM2_V2_SceneDoor *missing =
                                            &unresolved.doors.doors[j];
                                        if (missing->cell_index == 4u &&
                                            missing->gfx_source_bound &&
                                            !missing->panel_image_source_bound &&
                                            (unresolved.doors.
                                             panel_image_unresolved_mask &
                                             (1u << 4)))
                                            missing_image_reported = 1;
                                    }
                                }
                                *slot_index = saved_index;
                                if (!missing_image_reported) return 0;
                            }
                            dm2_v1_runtime_set_position(saved_map, saved_x,
                                                        saved_y, saved_dir);
                            game->current_level = saved_map;
                            view->dm2State.party_x = saved_x;
                            view->dm2State.party_y = saved_y;
                            view->dm2State.party_dir = saved_dir;
                            return 1;
                        }
                    }
                }
                return 0;
            }
    return 0;
}

/* SKWINSPX/src/v4/skguidrw.cpp:5082-5096 selects image distance-1,
 * retrying field zero when the mounted distance image is absent. */
static int dos_new_game_v2_far_door_images_check(M11_GameViewState *view)
{
    static const int8_t forward_x[4] = { 0, 1, 0, -1 };
    static const int8_t forward_y[4] = { -1, 0, 1, 0 };
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view->dm2BootProfile;
    DM2_V1_DungeonData *dungeon = profile ?
        (DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    DM2_V1_GameState *game = profile ?
        (DM2_V1_GameState *)profile->dm2_state : NULL;
    const DM2_V1_AssetLoader *loader = profile ?
        dm2_v1_boot_asset_loader(profile) : NULL;
    int saved_map, saved_x, saved_y, saved_dir;
    int found[2] = { 0, 0 };
    int selected_field[2] = { -1, -1 };
    int used_fallback[2] = { 0, 0 };
    if (!dungeon || !game || !loader ||
        !dm2_v1_runtime_get_party_pose(&saved_map, &saved_x, &saved_y,
                                       &saved_dir)) return 0;
    for (int distance = 2; distance <= 3; ++distance) {
        for (int map = 0; map < dungeon->level_count && !found[distance - 2];
             ++map) {
            for (int y = 0; y < dungeon->level_heights[map] &&
                            !found[distance - 2]; ++y) {
                for (int x = 0; x < dungeon->level_widths[map] &&
                                !found[distance - 2]; ++x) {
                    if (dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 4)
                        continue;
                    for (int dir = 0; dir < 4 && !found[distance - 2]; ++dir) {
                        int party_x = x - distance * forward_x[dir];
                        int party_y = y - distance * forward_y[dir];
                        DM2_V2_LiveScene scene;
                        if (dm2_v1_dungeon_get_square_type(dungeon, map,
                                party_x, party_y) != 1) continue;
                        dm2_v1_runtime_set_position(map, party_x, party_y, dir);
                        game->current_level = map;
                        view->dm2State.party_x = party_x;
                        view->dm2State.party_y = party_y;
                        view->dm2State.party_dir = dir;
                        if (!dm2_v2_live_scene_capture(profile, &scene)) continue;
                        for (int i = 0; i < scene.doors.count; ++i) {
                            const DM2_V2_SceneDoor *door = &scene.doors.doors[i];
                            DM2_V1_GdatEntryQueryReceipt image;
                            int field = distance - 1;
                            int fallback = 0;
                            if (door->source_x != x || door->source_y != y ||
                                door->forward != distance || door->state == 0u ||
                                !door->record_source_bound ||
                                !door->gfx_source_bound) continue;
                            if (!dm2_v1_query_gdat_entry_if_loadable(loader,
                                    DM2_GDAT_CATEGORY_DOORS,
                                    door->door_gfx_index,
                                    DM2_GDAT_ENTRY_TYPE_IMAGE, field,
                                    &image)) {
                                field = 0;
                                fallback = 1;
                                if (!dm2_v1_query_gdat_entry_if_loadable(
                                        loader, DM2_GDAT_CATEGORY_DOORS,
                                        door->door_gfx_index,
                                        DM2_GDAT_ENTRY_TYPE_IMAGE, field,
                                        &image)) continue;
                            }
                            if (!door->panel_image_source_bound ||
                                door->panel_image_field != field ||
                                door->panel_image_fallback != fallback ||
                                door->panel_image_receipt_hash !=
                                    image.receipt_hash ||
                                (scene.doors.panel_image_unresolved_mask &
                                 (1u << door->cell_index))) goto restore;
                            selected_field[distance - 2] = field;
                            used_fallback[distance - 2] = fallback;
                            found[distance - 2] = 1;
                            break;
                        }
                    }
                }
            }
        }
    }
restore:
    dm2_v1_runtime_set_position(saved_map, saved_x, saved_y, saved_dir);
    game->current_level = saved_map;
    view->dm2State.party_x = saved_x;
    view->dm2State.party_y = saved_y;
    view->dm2State.party_dir = saved_dir;
    if (found[0] && found[1])
        printf("PASS: mounted distance-2 field %d fallback %d, "
               "distance-3 field %d fallback %d\n",
               selected_field[0], used_fallback[0],
               selected_field[1], used_fallback[1]);
    return found[0] && found[1];
}

/* A mounted map-2 closed door at (19,10) is one step north of the floor at
 * (19,11). The V1 renderer consumes its four-command GDAT door plan in an
 * accepted frame, so the V2 intake must copy panel pixels before V1 rebuilds
 * that plan. SKProject SKWINDOS/dm2byh.cpp:3011-3139 DRAW_DOOR owns it. */
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
static int dos_live_door_batch_readback(const DM2_V2_LiveDoorBatch *batch,
    const uint8_t *framebuffer, const uint8_t rgb8[256][3], int physical)
{
    /* Isolate volume panels for the lighting readback. The complete source
     * batch is checked separately, including the later jamb and button passes. */
    DM2_V2_LiveDoorBatch volumes = {0};
    if (physical) {
        volumes.generation = batch->generation;
        volumes.plan_hash = batch->plan_hash;
        for (unsigned i = 0; i < batch->count; ++i)
            if (batch->volume_panel[i]) {
                volumes.panels[volumes.count] = batch->panels[i];
                volumes.volume_panel[volumes.count++] = 1;
            }
        if (!volumes.count) return 0;
        batch = &volumes;
    }
    enum { W = 224, H = 136 };
    DM2_V2_GPUFrameOwner owner = {0};
    DM2_V2_GPUCreature volume = {0};
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUSceneFrame lighting = {0};
    SDL_GPUDevice *device = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUFence *fence = NULL;
    SDL_GPUTextureCreateInfo ti = {0};
    SDL_GPUTransferBufferCreateInfo bi = {0};
    SDL_GPUColorTargetInfo target = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo transfer = {0};
    SDL_GPUCopyPass *copy;
    SDL_GPURenderPass *pass;
    size_t vs_size = 0, fs_size = 0;
    uint8_t *vs = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_VERT_SPV"), &vs_size);
    uint8_t *fs = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_FRAG_SPV"), &fs_size);
    uint8_t expected[W * H * 4] = {0}, volume_mask[W * H] = {0};
    size_t scene_vs_size = 0, scene_fs_size = 0, actor_vs_size = 0;
    uint8_t *scene_vs = NULL, *scene_fs = NULL, *actor_vs = NULL;
    int ok = 0, covered = 0;
    if (!vs || !fs || !SDL_InitSubSystem(SDL_INIT_VIDEO) ||
        !(device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL)))
        goto done;
    owner.device = device;
    if (physical) {
        scene_vs = read_shader(getenv("FIRESTAFF_DM2_SCENE_VERT_SPV"), &scene_vs_size);
        scene_fs = read_shader(getenv("FIRESTAFF_DM2_SCENE_FRAG_SPV"), &scene_fs_size);
        actor_vs = read_shader(getenv("FIRESTAFF_DM2_CREATURE_VERT_SPV"), &actor_vs_size);
        if (!scene_vs || !scene_fs || !actor_vs) goto done;
        shaders.vertex_code = scene_vs; shaders.vertex_size = scene_vs_size;
        shaders.fragment_code = scene_fs; shaders.fragment_size = scene_fs_size;
        shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
        if (!dm2_v2_gpu_scene_init(&owner.scene, device, W, H,
                SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, &shaders) ||
            !dm2_v2_gpu_creature_init(&volume, &owner.scene,
                actor_vs, actor_vs_size, scene_fs, scene_fs_size)) goto done;
        lighting.light_color[0] = lighting.light_color[1] = lighting.light_color[2] = 1;
        lighting.roughness_exposure[0] = 0.7f;
        lighting.roughness_exposure[1] = 1.0f;
    }
    owner.scene.width = W;
    owner.scene.height = H;
    owner.presentation_scale = 1;
    owner.wall_epoch = 1;
    dm2_v2_gpu_rgba_cache_init(&owner.wall_cache, device);
    if (!dm2_v2_gpu_wall_panel_init(&owner.wall_panel, device,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, vs, vs_size, fs, fs_size))
        goto done;
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    ti.width = W; ti.height = H;
    ti.layer_count_or_depth = ti.num_levels = 1;
    ti.sample_count = SDL_GPU_SAMPLECOUNT_1;
    owner.color = SDL_CreateGPUTexture(device, &ti);
    bi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    bi.size = sizeof(expected);
    download = SDL_CreateGPUTransferBuffer(device, &bi);
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!owner.color || !download || !commands) goto done;
    target.texture = owner.color;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.clear_color = (SDL_FColor){0, 0, 0, 1};
    pass = SDL_BeginGPURenderPass(commands, &target, 1, NULL);
    if (!pass) goto done;
    SDL_EndGPURenderPass(pass);
    if (!SDL_SubmitGPUCommandBuffer(commands)) { commands = NULL; goto done; }
    commands = NULL;
    if (!dm2_v2_gpu_draw_door_batch_with_volume(&owner, batch,
            physical ? &volume : NULL, physical ? &lighting : NULL)) goto done;
    for (unsigned i = 0; i < batch->count; ++i) {
        const DM2_V2_WallMaterialSnapshot *s = batch->panels[i];
        for (unsigned y = 0; y < s->destination_height; ++y)
            for (unsigned x = 0; x < s->destination_width; ++x) {
                unsigned sx = x * s->source_width / s->destination_width;
                unsigned sy = y * s->source_height / s->destination_height;
                const uint8_t *src;
                if (s->mirror_flip & 1u) sx = s->source_width - 1u - sx;
                if (s->mirror_flip & 2u) sy = s->source_height - 1u - sy;
                src = s->rgba + ((size_t)(s->source_y + sy) * s->width +
                                  s->source_x + sx) * 4u;
                if (!src[3]) continue;
                size_t pixel = (size_t)(s->destination_y + y) * W + s->destination_x + x;
                memcpy(expected + pixel * 4u, src, 4u);
                volume_mask[pixel] = batch->volume_panel[i];
                ++covered;
            }
    }
    for (int p = 0; p < W * H; ++p) {
        if (expected[p * 4 + 3] && memcmp(expected + p * 4,
            rgb8[framebuffer[(p / W + 40) * M11_FB_WIDTH + p % W]], 3u))
            goto done;
    }
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands || !(copy = SDL_BeginGPUCopyPass(commands))) goto done;
    region.texture = owner.color; region.w = W; region.h = H; region.d = 1;
    transfer.transfer_buffer = download;
    transfer.pixels_per_row = W; transfer.rows_per_layer = H;
    SDL_DownloadFromGPUTexture(copy, &region, &transfer);
    SDL_EndGPUCopyPass(copy);
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1)) goto done;
    {
        const uint8_t *actual = SDL_MapGPUTransferBuffer(device, download, false);
        if (!actual) goto done;
        ok = covered > 0;
        if (physical) {
            unsigned lit = 0;
            for (int p = 0; p < W * H; ++p)
                if (volume_mask[p] &&
                    (actual[p*4] || actual[p*4+1] || actual[p*4+2])) ++lit;
            ok = ok && lit > 0;
        } else {
            for (int p = 0; p < W * H && ok; ++p)
                for (int c = 0; c < 3; ++c)
                    if (abs((int)actual[p * 4 + c] - expected[p * 4 + c]) > 2)
                        ok = 0;
        }
        SDL_UnmapGPUTransferBuffer(device, download);
    }
done:
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (device) SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    dm2_v2_gpu_rgba_cache_clear(&owner.wall_cache);
    dm2_v2_gpu_wall_panel_destroy(&owner.wall_panel);
    dm2_v2_gpu_creature_destroy(&volume);
    if (physical) dm2_v2_gpu_scene_destroy(&owner.scene);
    if (owner.color) SDL_ReleaseGPUTexture(device, owner.color);
    if (device) SDL_DestroyGPUDevice(device);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    free(vs); free(fs); free(scene_vs); free(scene_fs); free(actor_vs);
    return ok;
}
#endif

#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
/* Change only the decoded in-memory tile, using the same low three state
 * bits as dm2_runtime_set_target_door_state. Restore the original tile even
 * when a frame or GPU check fails. */
static int dos_live_door_motion_check(M11_GameViewState *view, uint8_t *framebuffer)
{
    DM2_V1_BootProfile *profile = view->dm2BootProfile;
    DM2_V1_DungeonData *dungeon = profile ? profile->dungeon_data : NULL;
    DM2_V1_GameState *game = profile ? profile->dm2_state : NULL;
    int sm, sx, sy, sd, raw, ok = 0;
    uint32_t previous_hash = 0;
    if (!dungeon || !game || dungeon->level_count <= 2 ||
        (raw = dm2_v1_dungeon_get_tile_raw(dungeon, 2, 19, 10)) < 0 ||
        !dm2_v1_runtime_get_party_pose(&sm, &sx, &sy, &sd)) return 0;
    dm2_v1_runtime_set_position(2, 19, 11, 0);
    game->current_level = 2;
    view->dm2State.party_x = 19;
    view->dm2State.party_y = 11;
    view->dm2State.party_dir = 0;
    for (int state = 1; state <= 4; ++state) {
        DM2_V1_ViewportM11FrameReceipt frame = {0};
        DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
        DM2_V2_LiveDoorBatch batch = {0};
        DM2_V2_LiveScene scene;
        uint8_t rgb8[256][3];
        unsigned panels = 0;
        int valid = dm2_v1_dungeon_set_tile_raw(dungeon, 2, 19, 10,
            (uint16_t)((raw & ~7) | state)) == 0;
        if (valid) valid = dm2_v2_live_scene_capture(profile, &scene);
        if (valid) M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        valid = valid && view->dm2LastRuntimeFrameAccepted &&
            dm2_v1_runtime_last_m11_frame_receipt(&frame) &&
            frame.door_material_plan_hash != previous_hash &&
            dm2_v1_runtime_last_frame_ownership(&ownership) &&
            ownership.gdat_scene_colorkey <= 255u &&
            dm2_v2_live_scene_capture(profile, &scene) &&
            M11_Render_CopyIndexedPaletteRgb8(rgb8) &&
            dm2_v2_live_door_batch_capture(&frame,
                (uint8_t)ownership.gdat_scene_colorkey, (const uint8_t (*)[3])rgb8,
                framebuffer + 40 * M11_FB_WIDTH, M11_FB_WIDTH, &batch);
        if (valid) {
            for (unsigned i = 0; i < batch.count; ++i)
                if (batch.volume_panel[i]) ++panels;
            int source_ok = dos_live_door_batch_readback(&batch, framebuffer,
                    (const uint8_t (*)[3])rgb8, 0);
            int volume_ok = dos_live_door_batch_readback(&batch, framebuffer,
                    (const uint8_t (*)[3])rgb8, 1);
            valid = panels > 0 && source_ok && volume_ok;
            previous_hash = frame.door_material_plan_hash;
        }
        dm2_v2_live_door_batch_destroy(&batch);
        if (!valid) goto restore;
    }
    ok = 1;
restore:
    (void)dm2_v1_dungeon_set_tile_raw(dungeon, 2, 19, 10, (uint16_t)raw);
    dm2_v1_runtime_set_position(sm, sx, sy, sd);
    game->current_level = sm;
    view->dm2State.party_x = sx;
    view->dm2State.party_y = sy;
    view->dm2State.party_dir = sd;
    return ok;
}
#endif

/* Exercise the provisional unit-cell adapter from a mounted door identity.
 * The intermediate states are test overrides, not a recorded DOS animation. */
static int dos_door_leaf_pose_check(const DM2_V2_SceneDoor *source)
{
    const unsigned pct[6] = {100u, 75u, 50u, 25u, 0u, 100u};
    DM2_V2_SceneDoor door;
    DM2_V2_SceneDoorLeaves leaves;
    if (!source) return 0;
    for (unsigned direction = 0; direction < 2; ++direction)
        for (unsigned state = 0; state < 6; ++state) {
            float open = pct[state] * 0.01f;
            door = *source;
            door.state = (uint8_t)state;
            door.open_pct = (uint8_t)pct[state];
            door.opening_dir = (uint8_t)direction;
            if (!dm2_v2_scene_door_leaf_poses(&door, &leaves)) return 0;
            if (state == 0 || state == 5) {
                if (leaves.count) return 0;
            } else if (direction == 0 && state < 4) {
                if (leaves.count != 2 ||
                    leaves.leaves[0].width != (1.0f - open) * 0.5f ||
                    leaves.leaves[1].width != leaves.leaves[0].width ||
                    leaves.leaves[0].center[0] != door.right - (1.0f + open) * 0.25f ||
                    leaves.leaves[1].center[0] != door.right + (1.0f + open) * 0.25f ||
                    leaves.leaves[0].uv[0] != open * 0.5f ||
                    leaves.leaves[1].uv[2] != 1.0f - open * 0.5f)
                    return 0;
            } else {
                if (leaves.count != 1 || leaves.leaves[0].width != 1.0f ||
                    leaves.leaves[0].height != 1.0f - open ||
                    leaves.leaves[0].center[1] != -open * 0.5f ||
                    leaves.leaves[0].center[2] != door.forward ||
                    leaves.leaves[0].uv[1] != open) return 0;
            }
        }
    door = *source;
    door.panel_image_source_bound = 0;
    if (dm2_v2_scene_door_leaf_poses(&door, &leaves)) return 0;
    door = *source;
    door.open_pct ^= 1u;
    if (dm2_v2_scene_door_leaf_poses(&door, &leaves)) return 0;
    door = *source;
    door.record_source_bound = 0;
    return !dm2_v2_scene_door_leaf_poses(&door, &leaves);
}

static int dos_new_game_v2_same_frame_door_material_check(
    M11_GameViewState *view, int sample_gpu)
{
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view->dm2BootProfile;
    DM2_V1_DungeonData *dungeon = profile ?
        (DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    DM2_V1_GameState *game = profile ?
        (DM2_V1_GameState *)profile->dm2_state : NULL;
    DM2_V1_ViewportM11FrameReceipt receipt = {0}, stale;
    DM2_V1_RuntimeDoorPanelCopy *copy = NULL;
    DM2_V2_DoorMaterialSnapshot *snapshot = NULL;
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    DM2_V2_LiveDoorBatch batch = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
#endif
    DM2_V2_LiveScene scene;
    const DM2_V2_SceneDoor *target = NULL;
    DM2_V2_SceneDoorPanelPose panel_pose;
    uint8_t rgb8[256][3], framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    uint8_t accepted_frame[M11_FB_WIDTH * M11_FB_HEIGHT];
#endif
    int saved_map, saved_x, saved_y, saved_dir, ok = 0;
#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    (void)sample_gpu;
#endif
    if (!dungeon || !game || dungeon->level_count <= 2 ||
        dm2_v1_dungeon_get_square_type(dungeon, 2, 19, 10) != 4 ||
        dm2_v1_dungeon_get_square_type(dungeon, 2, 19, 11) != 1 ||
        !dm2_v1_runtime_get_party_pose(&saved_map, &saved_x, &saved_y,
                                       &saved_dir)) return 0;
    dm2_v1_runtime_set_position(2, 19, 11, 0);
    game->current_level = 2;
    view->dm2State.party_x = 19;
    view->dm2State.party_y = 11;
    view->dm2State.party_dir = 0;
    if (!dm2_v2_live_scene_capture(profile, &scene)) goto restore;
    for (int i = 0; i < scene.doors.count; ++i)
        if (scene.doors.doors[i].source_x == 19 &&
            scene.doors.doors[i].source_y == 10 &&
            scene.doors.doors[i].right == 0 &&
            scene.doors.doors[i].forward == 1)
            target = &scene.doors.doors[i];
    if (!target || !target->panel_image_source_bound ||
        !dos_door_leaf_pose_check(target) ||
        !dm2_v2_scene_door_panel_pose(target, &panel_pose) ||
        panel_pose.center[0] != 0.0f || panel_pose.center[2] != 1.0f ||
        panel_pose.width != 1.0f || panel_pose.height != 1.0f)
        goto restore;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&receipt) ||
        !receipt.valid || !receipt.door_material_plan_consumed ||
        !receipt.door_material_plan_hash ||
        receipt.door_material_plan_command_count <= 0 ||
        !M11_Render_CopyIndexedPaletteRgb8(rgb8)) goto restore;
    stale = receipt;
    stale.door_material_plan_hash ^= 1u;
    {
        DM2_V1_RuntimeDoorPanelCopy *wrong =
            dm2_v1_runtime_copy_last_door_panel_command(&stale, 0u);
        if (wrong) {
            dm2_v1_runtime_free_door_panel_copy(wrong);
            goto restore;
        }
    }
    for (unsigned i = 0u;
         i < (unsigned)receipt.door_material_plan_command_count; ++i) {
        copy = dm2_v1_runtime_copy_last_door_panel_command(&receipt, i);
        if (copy) break;
    }
    if (!copy || copy->frame_door_plan_hash !=
            receipt.door_material_plan_hash ||
        copy->frame_map_load_token != receipt.map_load_token ||
        copy->command.kind != DM2_V1_GDAT_DOOR_PANEL ||
        copy->command.category != DM2_GDAT_CATEGORY_DOORS ||
        copy->command.entry_index != target->door_gfx_index ||
        copy->command.field != target->panel_image_field ||
        copy->command.view_square != DM2_SQ_D1C ||
        copy->command.door_state != target->state ||
        copy->command.pixels != copy->pixels ||
        copy->command.material_source_bytes != NULL ||
        copy->pixel_count !=
            (size_t)copy->command.width * copy->command.height)
        goto restore;
    snapshot = dm2_v2_door_material_snapshot_create(&copy->command, rgb8);
    if (!snapshot || snapshot->decoded_hash != copy->command.decoded_hash ||
        snapshot->palette_hash != copy->command.palette_hash ||
        snapshot->source_x != copy->command.source_x ||
        snapshot->source_y != copy->command.source_y ||
        snapshot->source_width != copy->command.source_width ||
        snapshot->source_height != copy->command.source_height ||
        snapshot->rect_x != copy->command.rect_x ||
        snapshot->rect_y != copy->command.rect_y ||
        snapshot->rect_width != copy->command.rect_width ||
        snapshot->rect_height != copy->command.rect_height)
        goto restore;
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    if (sample_gpu == 2 &&
        (!dm2_v1_runtime_last_frame_ownership(&ownership) ||
         ownership.gdat_scene_colorkey > 255u ||
         !dm2_v2_live_door_batch_capture(&receipt,
             (uint8_t)ownership.gdat_scene_colorkey, rgb8,
             framebuffer + 40 * M11_FB_WIDTH, M11_FB_WIDTH, &batch) ||
         batch.count != (unsigned)receipt.door_material_plan_command_count))
        goto restore;
#endif
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    if (sample_gpu == 2) memcpy(accepted_frame, framebuffer, sizeof(accepted_frame));
#endif
    /* A repeated pose can have the same plan and palette hashes. An old
     * receipt must still be rejected after the next runtime frame. */
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    {
        DM2_V1_ViewportM11FrameReceipt next = {0};
        DM2_V1_RuntimeDoorPanelCopy *wrong;
        if (!view->dm2LastRuntimeFrameAccepted ||
            !dm2_v1_runtime_last_m11_frame_receipt(&next) ||
            next.frame_generation == receipt.frame_generation ||
            next.door_material_plan_hash != receipt.door_material_plan_hash ||
            next.palette_hash != receipt.palette_hash)
            goto restore;
        wrong = dm2_v1_runtime_copy_last_door_panel_command(&receipt, 0u);
        if (wrong) {
            dm2_v1_runtime_free_door_panel_copy(wrong);
            goto restore;
        }
    }
    ok = 1;
restore:
    dm2_v1_runtime_set_position(saved_map, saved_x, saved_y, saved_dir);
    game->current_level = saved_map;
    view->dm2State.party_x = saved_x;
    view->dm2State.party_y = saved_y;
    view->dm2State.party_dir = saved_dir;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (ok && (!copy || !snapshot || !snapshot->rgba ||
               copy->command.pixels != copy->pixels ||
               snapshot->rgba_size == 0u)) ok = 0;
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    if (ok && sample_gpu == 2) ok = dos_live_door_batch_readback(&batch, accepted_frame, rgb8, 0);
    if (ok && sample_gpu == 1) {
        SDL_GPUDevice *device = NULL;
        SDL_GPUTexture *material = NULL;
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            ok = 77;
        } else {
            device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV,
                false, NULL);
            if (!device) {
                ok = 77;
            } else {
                material = dm2_v2_gpu_door_material_upload_snapshot(
                    device, snapshot);
                if (!material || !render_panel_readback(device, material,
                        snapshot, snapshot->rgba)) ok = 0;
            }
        }
        if (device) SDL_WaitForGPUIdle(device);
        if (material) SDL_ReleaseGPUTexture(device, material);
        if (device) SDL_DestroyGPUDevice(device);
    }
    dm2_v2_live_door_batch_destroy(&batch);
#endif
    dm2_v2_door_material_snapshot_free(snapshot);
    dm2_v1_runtime_free_door_panel_copy(copy);
    if (ok == 1) puts(sample_gpu ?
        "PASS: accepted DOS door frame sampled through V2 GPU panel" :
        "PASS: accepted DOS door frame copied into V2 material snapshot");
    return ok;
}

/* A V2 wall texture must own only a panel actually consumed by this frame.
 * SKProject c_gui_vp.cpp::DM2_DRAW_WALL selects the parity image and the
 * source RECT_0x2be+cell crop before the destination blit. */
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
static int dos_new_game_v2_wall_gpu_upload_check(
    const DM2_V2_WallMaterialSnapshot *snapshot, int sample_panel)
{
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUCopyPass *pass = NULL;
    SDL_GPUFence *fence = NULL;
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo destination = {0};
    const void *mapped;
    int result = 0;
    if (!snapshot || !snapshot->rgba || !snapshot->rgba_size) return 0;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
    if (!device) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return 77;
    }
    texture = dm2_v2_gpu_wall_material_upload_snapshot(device, snapshot);
    if (!texture) goto done;
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transfer_info.size = (Uint32)snapshot->rgba_size;
    download = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    if (!download) goto done;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) goto done;
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto done;
    region.texture = texture;
    region.w = snapshot->width;
    region.h = snapshot->height;
    region.d = 1u;
    destination.transfer_buffer = download;
    destination.pixels_per_row = snapshot->width;
    destination.rows_per_layer = snapshot->height;
    SDL_DownloadFromGPUTexture(pass, &region, &destination);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1u)) goto done;
    mapped = SDL_MapGPUTransferBuffer(device, download, false);
    if (!mapped) goto done;
    result = memcmp(mapped, snapshot->rgba, snapshot->rgba_size) == 0;
    SDL_UnmapGPUTransferBuffer(device, download);
    if (result && sample_panel) {
        const char *vert_path = getenv("FIRESTAFF_DM2_WALL_PANEL_VERT_SPV");
        const char *frag_path = getenv("FIRESTAFF_DM2_WALL_PANEL_FRAG_SPV");
        size_t vert_size = 0u, frag_size = 0u;
        uint8_t *vert = read_shader(vert_path, &vert_size);
        uint8_t *frag = read_shader(frag_path, &frag_size);
        DM2_V2_GPUWallPanel panel = {0};
        SDL_GPUTextureCreateInfo color_info = {0};
        SDL_GPUTexture *color = NULL;
        SDL_GPUTransferBuffer *pixels = NULL;
        SDL_GPUTransferBufferCreateInfo pixels_info = {0};
        SDL_GPUCommandBuffer *draw_commands = NULL;
        SDL_GPUCopyPass *draw_copy = NULL;
        SDL_GPUFence *draw_fence = NULL;
        const uint8_t *rendered = NULL;
        unsigned opaque_pixels = 0u;
        if (!vert || !frag || !dm2_v2_gpu_wall_panel_init(&panel, device,
                SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB,
                vert, vert_size, frag, frag_size)) result = 0;
        color_info.type = SDL_GPU_TEXTURETYPE_2D;
        color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
        color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        color_info.width = 224u;
        color_info.height = 136u;
        color_info.layer_count_or_depth = 1u;
        color_info.num_levels = 1u;
        color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
        pixels_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
        pixels_info.size = 224u * 136u * 4u;
        if (result) {
            color = SDL_CreateGPUTexture(device, &color_info);
            pixels = SDL_CreateGPUTransferBuffer(device, &pixels_info);
            draw_commands = SDL_AcquireGPUCommandBuffer(device);
            if (!color || !pixels || !draw_commands ||
                !dm2_v2_gpu_wall_panel_draw(&panel, draw_commands, color,
                    texture, snapshot, 224u, 136u, SDL_GPU_LOADOP_CLEAR))
                result = 0;
        }
        if (result) {
            SDL_GPUTextureRegion rendered_region = {0};
            SDL_GPUTextureTransferInfo rendered_destination = {0};
            draw_copy = SDL_BeginGPUCopyPass(draw_commands);
            if (!draw_copy) result = 0;
            rendered_region.texture = color;
            rendered_region.w = 224u;
            rendered_region.h = 136u;
            rendered_region.d = 1u;
            rendered_destination.transfer_buffer = pixels;
            rendered_destination.pixels_per_row = 224u;
            rendered_destination.rows_per_layer = 136u;
            if (result) SDL_DownloadFromGPUTexture(draw_copy,
                &rendered_region, &rendered_destination);
            if (draw_copy) SDL_EndGPUCopyPass(draw_copy);
            draw_copy = NULL;
            draw_fence = SDL_SubmitGPUCommandBufferAndAcquireFence(draw_commands);
            draw_commands = NULL;
            if (!draw_fence || !SDL_WaitForGPUFences(device, true,
                    &draw_fence, 1u) ||
                !(rendered = SDL_MapGPUTransferBuffer(device, pixels, false)))
                result = 0;
        }
        if (result) for (unsigned y = 0u; y < 136u && result; ++y)
            for (unsigned x = 0u; x < 224u && result; ++x) {
                unsigned dx = x - snapshot->destination_x;
                unsigned dy = y - snapshot->destination_y;
                int inside = x >= snapshot->destination_x &&
                    y >= snapshot->destination_y &&
                    dx < snapshot->destination_width &&
                    dy < snapshot->destination_height;
                unsigned sx = 0u, sy = 0u;
                const uint8_t *expected = NULL;
                const uint8_t *actual = rendered + ((size_t)y * 224u + x) * 4u;
                if (inside) {
                    sx = dx * snapshot->source_width / snapshot->destination_width;
                    sy = dy * snapshot->source_height / snapshot->destination_height;
                    if (snapshot->mirror_flip & 1u)
                        sx = snapshot->source_width - 1u - sx;
                    if (snapshot->mirror_flip & 2u)
                        sy = snapshot->source_height - 1u - sy;
                    expected = snapshot->rgba +
                        ((size_t)(snapshot->source_y + sy) * snapshot->width +
                         snapshot->source_x + sx) * 4u;
                    if (expected[3]) ++opaque_pixels;
                }
                for (unsigned c = 0u; c < 3u; ++c) {
                    int want = expected && expected[3] ? expected[c] : 0;
                    if ((int)actual[c] < want - 1 ||
                        (int)actual[c] > want + 1) result = 0;
                }
                if (actual[3] != 255u) result = 0;
                if (!result) fprintf(stderr,
                    "wall sample mismatch at %u,%u cell %u: %u,%u,%u,%u\n",
                    x, y, snapshot->skproject_cell, actual[0], actual[1],
                    actual[2], actual[3]);
            }
        if (result && !opaque_pixels) result = 0;
        if (rendered) SDL_UnmapGPUTransferBuffer(device, pixels);
        SDL_WaitForGPUIdle(device);
        if (draw_fence) SDL_ReleaseGPUFence(device, draw_fence);
        if (draw_copy) SDL_EndGPUCopyPass(draw_copy);
        if (draw_commands) SDL_CancelGPUCommandBuffer(draw_commands);
        if (pixels) SDL_ReleaseGPUTransferBuffer(device, pixels);
        if (color) SDL_ReleaseGPUTexture(device, color);
        dm2_v2_gpu_wall_panel_destroy(&panel);
        free(vert);
        free(frag);
    }
done:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    SDL_DestroyGPUDevice(device);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return result;
}
#endif

static int dos_new_game_v2_same_frame_wall_material_check(
    M11_GameViewState *view, uint8_t *framebuffer, int sample_gpu)
{
    DM2_V1_ViewportM11FrameReceipt frame = {0}, stale, next = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V1_RuntimeWallPanelCopy *copy = NULL, *saved = NULL;
    DM2_V2_WallMaterialSnapshot *composite_snapshots[32] = {0};
    int composite_passes[32] = {0};
    uint8_t rgb8[256][3];
    uint8_t first_pixel = 0u;
    unsigned copied = 0u;
    unsigned composite_count = 0u;
    int gpu_unavailable = 0;
#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    (void)sample_gpu;
#endif
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&frame) ||
        !dm2_v1_runtime_last_frame_ownership(&ownership) ||
        !frame.valid || ownership.is_outdoor ||
        !frame.wall_material_plan_hash ||
        !frame.gdat_wall_material_plan_consumed ||
        ownership.gdat_scene_colorkey > 255u ||
        !M11_Render_CopyIndexedPaletteRgb8(rgb8) ||
        !ownership.wall_source_cell_consumed_mask ||
        ownership.wall_source_cell_consumed_mask !=
            ownership.wall_source_cell_required_mask)
        return 0;
    stale = frame;
    stale.wall_material_plan_hash ^= 1u;
    if ((copy = dm2_v1_runtime_copy_last_wall_panel_command(
            &stale, 0u)) != NULL) goto fail;
    for (unsigned cell = 0u; cell < 32u; ++cell) {
        if (!(ownership.wall_source_cell_consumed_mask &
              (UINT32_C(1) << cell))) continue;
        copy = dm2_v1_runtime_copy_last_wall_panel_command(&frame, cell);
        if (!copy || copy->frame_wall_plan_hash !=
                frame.wall_material_plan_hash ||
            copy->frame_map_load_token != frame.map_load_token ||
            copy->command.skproject_cell != cell ||
            copy->command.pixels != copy->pixels ||
            copy->command.material_source_bytes != NULL ||
            copy->pixel_count !=
                (size_t)copy->command.width * copy->command.height ||
            !copy->command.source_width || !copy->command.source_height ||
            !copy->command.destination_width ||
            !copy->command.destination_height ||
            !copy->command.geometry_hash) goto fail;
        {
            DM2_V2_WallMaterialSnapshot *snapshot =
                dm2_v2_wall_material_snapshot_create(&copy->command,
                    (uint8_t)ownership.gdat_scene_colorkey, rgb8);
            int matches = snapshot && snapshot->rgba_size ==
                copy->pixel_count * 4u &&
                snapshot->geometry_hash == copy->command.geometry_hash &&
                snapshot->destination_x == copy->command.destination_x &&
                snapshot->destination_y == copy->command.destination_y &&
                snapshot->destination_width == copy->command.destination_width &&
                snapshot->destination_height == copy->command.destination_height;
            if (matches) for (size_t pixel = 0u; pixel < copy->pixel_count; ++pixel) {
                uint8_t raw = copy->pixels[pixel];
                uint8_t index = raw < 16u
                    ? copy->command.palette16[raw] : raw;
                if (memcmp(snapshot->rgba + pixel * 4u, rgb8[index], 3u) ||
                    snapshot->rgba[pixel * 4u + 3u] !=
                        (raw == (uint8_t)ownership.gdat_scene_colorkey
                             ? 0u : 255u)) {
                    matches = 0;
                    break;
                }
            }
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
            if (matches && sample_gpu == 2 && copied != 0u) {
                int gpu_result = dos_new_game_v2_wall_gpu_upload_check(
                    snapshot, 1);
                if (gpu_result == 77) gpu_unavailable = 1;
                matches = gpu_result == 1;
            }
#endif
            if (matches && sample_gpu == 3) {
                int pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                    (int)cell);
                unsigned position = composite_count;
                if (pass < 0 || composite_count >= 32u) matches = 0;
                else {
                    while (position > 0u &&
                           composite_passes[position - 1u] > pass) {
                        composite_passes[position] = composite_passes[position - 1u];
                        composite_snapshots[position] =
                            composite_snapshots[position - 1u];
                        --position;
                    }
                    composite_passes[position] = pass;
                    composite_snapshots[position] = snapshot;
                    ++composite_count;
                }
            }
            if (sample_gpu != 3 || !matches)
                dm2_v2_wall_material_snapshot_free(snapshot);
            if (!matches) goto fail;
        }
        if (copied == 0u) {
            saved = copy;
            first_pixel = copy->pixels[0];
        } else {
            dm2_v1_runtime_free_wall_panel_copy(copy);
            copy = NULL;
        }
        ++copied;
    }
    copy = saved;
    saved = NULL;
    if (!copied || !copy) goto fail;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&next) ||
        next.frame_generation == frame.frame_generation ||
        copy->pixels[0] != first_pixel) goto fail;
    {
        DM2_V1_RuntimeWallPanelCopy *old =
            dm2_v1_runtime_copy_last_wall_panel_command(
                &frame, copy->command.skproject_cell);
        if (old) {
            dm2_v1_runtime_free_wall_panel_copy(old);
            goto fail;
        }
    }
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    if (sample_gpu == 3) {
        SDL_GPUDevice *device = NULL;
        int gpu_result = 0;
        dm2_v1_runtime_free_wall_panel_copy(copy);
        copy = NULL;
        if (composite_count != copied) goto fail;
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            gpu_unavailable = 1;
            goto fail;
        }
        device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
        if (device) {
            gpu_result = dm2_v2_gpu_wall_composite_check(device,
                (const DM2_V2_WallMaterialSnapshot *const *)composite_snapshots,
                composite_count);
            SDL_WaitForGPUIdle(device);
            SDL_DestroyGPUDevice(device);
        } else gpu_unavailable = 1;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        if (gpu_result != 1) goto fail;
    }
    if (sample_gpu && sample_gpu != 3) {
        DM2_V2_WallMaterialSnapshot *snapshot =
            dm2_v2_wall_material_snapshot_create(&copy->command,
                (uint8_t)ownership.gdat_scene_colorkey, rgb8);
        int gpu_result;
        if (!snapshot) goto fail;
        dm2_v1_runtime_free_wall_panel_copy(copy);
        copy = NULL;
        gpu_result = dos_new_game_v2_wall_gpu_upload_check(snapshot,
            sample_gpu == 2);
        dm2_v2_wall_material_snapshot_free(snapshot);
        if (gpu_result != 1) return gpu_result;
    }
#endif
    for (unsigned i = 0u; i < composite_count; ++i)
        dm2_v2_wall_material_snapshot_free(composite_snapshots[i]);
    dm2_v1_runtime_free_wall_panel_copy(copy);
    printf("PASS: %u accepted DOS wall panels reached V2 %s\n",
           copied, sample_gpu == 3 ? "GPU ordered composition" :
               sample_gpu == 2 ? "GPU sampled readback" :
               sample_gpu ? "GPU byte readback" : "owned RGBA");
    return 1;
fail:
    dm2_v1_runtime_free_wall_panel_copy(copy);
    dm2_v1_runtime_free_wall_panel_copy(saved);
    for (unsigned i = 0u; i < composite_count; ++i)
        dm2_v2_wall_material_snapshot_free(composite_snapshots[i]);
    return gpu_unavailable ? 77 : 0;
}

static uint32_t dos_v2_wall_rgba_hash(const uint8_t *bytes, size_t count)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0u; i < count; ++i) {
        hash ^= bytes[i];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

static double dos_v2_wall_benchmark_milliseconds(
    const struct timespec *start, const struct timespec *end)
{
    return (double)(end->tv_sec - start->tv_sec) * 1000.0 +
        (double)(end->tv_nsec - start->tv_nsec) / 1000000.0;
}

static int dos_new_game_v2_wall_batch_benchmark(
    M11_GameViewState *view, uint8_t *framebuffer)
{
    enum { SAMPLES = 200 };
    DM2_V1_ViewportM11FrameReceipt frame = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V2_LiveWallBatchCache cache = {0};
    struct timespec start, end;
    uint8_t rgb8[256][3];
    double uncached_ms, cached_ms;
    int reused = 0;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&frame) ||
        !dm2_v1_runtime_last_frame_ownership(&ownership) ||
        !M11_Render_CopyIndexedPaletteRgb8(rgb8) ||
        !timespec_get(&start, TIME_UTC)) return 0;
    for (unsigned i = 0u; i < SAMPLES; ++i) {
        DM2_V2_LiveWallBatch batch = {0};
        if (!dm2_v2_live_wall_batch_capture(
                &frame, &ownership, rgb8, &batch)) return 0;
        dm2_v2_live_wall_batch_destroy(&batch);
    }
    if (!timespec_get(&end, TIME_UTC)) return 0;
    uncached_ms = dos_v2_wall_benchmark_milliseconds(&start, &end);
    if (!dm2_v2_live_wall_batch_cache_capture(
            &cache, &frame, &ownership, rgb8, &reused) || reused ||
        !timespec_get(&start, TIME_UTC)) goto fail;
    for (unsigned i = 0u; i < SAMPLES; ++i)
        if (!dm2_v2_live_wall_batch_cache_capture(
                &cache, &frame, &ownership, rgb8, &reused) || !reused)
            goto fail;
    if (!timespec_get(&end, TIME_UTC)) goto fail;
    cached_ms = dos_v2_wall_benchmark_milliseconds(&start, &end);
    printf("DM2 DOS wall batch %u repeats: uncached %.3f ms, cached %.3f ms; "
           "CPU capture only, no GPU draw\n",
           SAMPLES, uncached_ms, cached_ms);
    dm2_v2_live_wall_batch_cache_destroy(&cache);
    return 1;
fail:
    dm2_v2_live_wall_batch_cache_destroy(&cache);
    return 0;
}

#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
/* Return the number of source-keyed foreground wall pixels crossing a
 * single creature. When pixels are supplied, verify the GPU replay. */
static int dos_creature_wall_replay_pixels(const DM2_V2_LiveScene *live,
    const DM2_V2_LiveWallBatch *walls, const uint8_t *pixels)
{
    const DM2_V1_CreatureAssetBlit *b;
    int count = 0;
    if (live->creature_blits.count != 1) return 0;
    b = &live->creature_blits.blits[0];
    if (b->source_pass < 0) return 0;
    for (int y = 0; y < 136; ++y) for (int x = 0; x < 224; ++x) {
        const uint8_t *expected = NULL;
        if (x < b->dst_rect.x || x >= b->dst_rect.x + b->dst_rect.w ||
            y < b->dst_rect.y || y >= b->dst_rect.y + b->dst_rect.h) continue;
        for (unsigned j = 0; j < walls->count; ++j) {
            const DM2_V2_WallMaterialSnapshot *w = walls->panels[j];
            int sx, sy, pass;
            const uint8_t *sample;
            if (!w || !w->destination_width || !w->destination_height) continue;
            pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(w->skproject_cell);
            if (pass < b->source_pass || x < w->destination_x ||
                y < w->destination_y ||
                x >= w->destination_x + w->destination_width ||
                y >= w->destination_y + w->destination_height) continue;
            sx = (x - w->destination_x) * w->source_width / w->destination_width;
            sy = (y - w->destination_y) * w->source_height / w->destination_height;
            if (w->mirror_flip & 1) sx = w->source_width - 1 - sx;
            if (w->mirror_flip & 2) sy = w->source_height - 1 - sy;
            sx += w->source_x;
            sy += w->source_y;
            sample = w->rgba + ((size_t)sy * w->width + sx) * 4;
            if (sample[3] >= 128) expected = sample;
        }
        if (!expected) continue;
        if (pixels) {
            const uint8_t *actual = pixels + (y * 224 + x) * 4;
            for (int c = 0; c < 3; ++c)
                if (abs((int)actual[c] - (int)expected[c]) > 2) {
                    fprintf(stderr, "Wall replay mismatch at %d,%d: %u != %u\n",
                        x, y, actual[c], expected[c]);
                    return -1;
                }
        }
        ++count;
    }
    return count;
}

static int dos_live_creature_gpu_draw(DM2_V1_BootProfile *profile,
    const DM2_V2_LiveScene *live, const DM2_V2_LiveWallBatch *walls,
    const uint8_t rgb8[256][3], const DM2_V2_LiveDoorBatch *doors,
    int physical)
{
    /* A controlled keyed foreground panel tests replay over the authentic
     * creature. The dungeon batch is independently checked by eligibility. */
    uint8_t keyed_rgba[8] = {220, 40, 20, 255, 0, 0, 0, 0};
    DM2_V2_WallMaterialSnapshot keyed = {0};
    DM2_V2_LiveWallBatch replay = {0};
    DM2_V2_LiveScene ordered = *live;
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *color = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUFence *fence = NULL;
    uint8_t *door_before = NULL;
    DM2_V2_GPULiveCreatures *cache = NULL;
    DM2_V2_GPUFrameOwner owner = {0};
    DM2_V2_GPUCreature door_volume = {0};
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUSceneFrame light = {0};
    SDL_GPUTextureCreateInfo ti = {0};
    SDL_GPUTransferBufferCreateInfo bi = {0};
    SDL_GPUColorTargetInfo target = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo dest = {0};
    SDL_GPUCopyPass *copy;
    SDL_GPURenderPass *pass;
    size_t vs_size = 0, fs_size = 0, cube_size = 0;
    size_t wall_vs_size = 0, wall_fs_size = 0;
    uint8_t *vs = read_shader(getenv("FIRESTAFF_DM2_CREATURE_VERT_SPV"), &vs_size);
    uint8_t *fs = read_shader(getenv("FIRESTAFF_DM2_SCENE_FRAG_SPV"), &fs_size);
    uint8_t *cube = read_shader(getenv("FIRESTAFF_DM2_SCENE_VERT_SPV"), &cube_size);
    uint8_t *wall_vs = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_VERT_SPV"), &wall_vs_size);
    uint8_t *wall_fs = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_FRAG_SPV"), &wall_fs_size);
    int result = 0;
    if (!walls || live->creature_blits.count != 1 ||
        live->creature_blits.blits[0].source_pass < 0) goto done;
    /* Exercise a proven traversal pass independently of the V1 fallback
     * ordering used by this particular DB4 creature. */
    ordered.creature_blits.blits[0].source_pass = 0;
    keyed.rgba = keyed_rgba;
    keyed.rgba_size = sizeof(keyed_rgba);
    keyed.width = keyed.source_width = 2;
    keyed.height = keyed.source_height = 1;
    keyed.destination_width = 224;
    keyed.destination_height = 136;
    {
        int cell;
        for (cell = 0; cell < 256; ++cell) {
            int pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
            if (pass >= ordered.creature_blits.blits[0].source_pass) break;
        }
        if (cell == 256) goto done;
        keyed.skproject_cell = (uint8_t)cell;
    }
    replay.count = 1;
    replay.panels[0] = &keyed;
    if (dos_creature_wall_replay_pixels(&ordered, &replay, NULL) <= 0) goto done;
    if (!vs || !fs || !cube || !wall_vs || !wall_fs) goto done;
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO) ||
        !(device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL))) {
        result = 77;
        goto done;
    }
    shaders.vertex_code = cube;
    shaders.vertex_size = cube_size;
    shaders.fragment_code = fs;
    shaders.fragment_size = fs_size;
    shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
    if (!dm2_v2_gpu_scene_init(&owner.scene, device, 224, 136,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, &shaders)) goto done;
    dm2_v2_gpu_rgba_cache_init(&owner.wall_cache, device);
    owner.wall_epoch = 1;
    if (!dm2_v2_gpu_wall_panel_init(&owner.wall_panel, device,
            owner.scene.color_format, wall_vs, wall_vs_size,
            wall_fs, wall_fs_size)) goto done;
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    ti.width = 224;
    ti.height = 136;
    ti.layer_count_or_depth = ti.num_levels = 1;
    ti.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color = SDL_CreateGPUTexture(device, &ti);
    bi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    bi.size = 224 * 136 * 4;
    download = SDL_CreateGPUTransferBuffer(device, &bi);
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!color || !download || !commands) goto done;
    target.texture = color;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    pass = SDL_BeginGPURenderPass(commands, &target, 1, NULL);
    if (!pass) goto done;
    SDL_EndGPURenderPass(pass);
    if (!SDL_SubmitGPUCommandBuffer(commands)) {
        commands = NULL;
        goto done;
    }
    commands = NULL;
    owner.device = device;
    owner.color = color;
    owner.presentation_scale = 1;
    light.light_color[0] = light.light_color[1] = light.light_color[2] = 1;
    light.roughness_exposure[0] = .7f;
    light.roughness_exposure[1] = 1;
    if (doors) {
        const uint8_t *pixels;
        door_before = malloc(224u * 136u * 4u);
        if (!door_before) goto done;
        if (physical) {
            if (!dm2_v2_gpu_creature_init(&door_volume, &owner.scene,
                    vs, vs_size, fs, fs_size) ||
                !dm2_v2_gpu_draw_door_batch_with_volume(
                    &owner, doors, &door_volume, &light)) goto done;
        } else if (!dm2_v2_gpu_draw_door_batch(&owner, doors)) goto done;
        commands = SDL_AcquireGPUCommandBuffer(device);
        if (!commands || !(copy = SDL_BeginGPUCopyPass(commands))) goto done;
        region.texture = color;
        region.w = 224; region.h = 136; region.d = 1;
        dest.transfer_buffer = download;
        dest.pixels_per_row = 224; dest.rows_per_layer = 136;
        SDL_DownloadFromGPUTexture(copy, &region, &dest);
        SDL_EndGPUCopyPass(copy);
        fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
        commands = NULL;
        if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1)) goto done;
        pixels = SDL_MapGPUTransferBuffer(device, download, false);
        if (!pixels) goto done;
        memcpy(door_before, pixels, 224u * 136u * 4u);
        SDL_UnmapGPUTransferBuffer(device, download);
        SDL_ReleaseGPUFence(device, fence);
        fence = NULL;
    }
    if (!dm2_v2_gpu_live_creatures_draw(&cache, &owner, profile, live, walls,
            rgb8, &light, vs, vs_size, fs, fs_size)) goto done;
    if (!doors && !dm2_v2_gpu_live_creatures_draw(&cache, &owner, profile,
            &ordered, &replay, rgb8, &light, vs, vs_size, fs, fs_size))
        goto done;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands || !(copy = SDL_BeginGPUCopyPass(commands))) goto done;
    region.texture = color;
    region.w = 224;
    region.h = 136;
    region.d = 1;
    dest.transfer_buffer = download;
    dest.pixels_per_row = 224;
    dest.rows_per_layer = 136;
    SDL_DownloadFromGPUTexture(copy, &region, &dest);
    SDL_EndGPUCopyPass(copy);
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1)) goto done;
    {
        const uint8_t *pixels = SDL_MapGPUTransferBuffer(device, download, false);
        if (!pixels) goto done;
        if (doors) {
            unsigned checked = 0, creature_changed = 0, shaded = 0;
            const DM2_V1_ViewportRect *r = &live->creature_blits.blits[0].dst_rect;
            for (int y = 0; y < 136; ++y) for (int x = 0; x < 224; ++x) {
                const uint8_t *expected = NULL;
                int wall = 0, closed = 0;
                if (x >= r->x && x < r->x + r->w &&
                    y >= r->y && y < r->y + r->h) {
                    if (memcmp(pixels + (y * 224 + x) * 4,
                               door_before + (y * 224 + x) * 4, 3u))
                        ++creature_changed;
                    continue;
                }
                for (unsigned j = 0; j < walls->count; ++j) {
                    const DM2_V2_WallMaterialSnapshot *w = walls->panels[j];
                    int pass;
                    if (!w || r->x >= w->destination_x + w->destination_width ||
                        r->x + r->w <= w->destination_x ||
                        r->y >= w->destination_y + w->destination_height ||
                        r->y + r->h <= w->destination_y) continue;
                    pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(w->skproject_cell);
                    if (pass >= live->creature_blits.blits[0].source_pass &&
                        x >= w->destination_x && y >= w->destination_y &&
                        x < w->destination_x + w->destination_width &&
                        y < w->destination_y + w->destination_height) wall = 1;
                }
                if (wall) continue;
                for (unsigned j = 0; j < doors->count; ++j) {
                    const DM2_V2_WallMaterialSnapshot *d = doors->panels[j];
                    if (x < d->destination_x || y < d->destination_y ||
                        x >= d->destination_x + d->destination_width ||
                        y >= d->destination_y + d->destination_height) continue;
                    const uint8_t *src = d->rgba +
                        ((size_t)(y - d->destination_y) * d->width +
                         x - d->destination_x) * 4u;
                    if (src[3]) {
                        expected = src;
                        closed = doors->volume_panel[j];
                    }
                }
                if (!expected) continue;
                ++checked;
                if (physical && closed) {
                    const uint8_t *actual = pixels + (y * 224 + x) * 4;
                    if ((actual[0] || actual[1] || actual[2]) &&
                        (abs((int)actual[0] - expected[0]) > 2 ||
                         abs((int)actual[1] - expected[1]) > 2 ||
                         abs((int)actual[2] - expected[2]) > 2)) ++shaded;
                    continue;
                }
                if (abs((int)pixels[(y*224+x)*4] - expected[0]) > 2 ||
                    abs((int)pixels[(y*224+x)*4+1] - expected[1]) > 2 ||
                    abs((int)pixels[(y*224+x)*4+2] - expected[2]) > 2) {
                    SDL_UnmapGPUTransferBuffer(device, download);
                    goto done;
                }
            }
            result = checked > 0 && creature_changed > 0 && (!physical || shaded > 0);
        } else result = dos_creature_wall_replay_pixels(&ordered, &replay, pixels) > 0;
        SDL_UnmapGPUTransferBuffer(device, download);
    }
done:
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (device) SDL_WaitForGPUIdle(device);
    dm2_v2_gpu_live_creatures_destroy(&cache);
    dm2_v2_gpu_creature_destroy(&door_volume);
    dm2_v2_gpu_rgba_cache_clear(&owner.wall_cache);
    dm2_v2_gpu_wall_panel_destroy(&owner.wall_panel);
    dm2_v2_gpu_scene_destroy(&owner.scene);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (color) SDL_ReleaseGPUTexture(device, color);
    if (device) SDL_DestroyGPUDevice(device);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    free(vs);
    free(fs);
    free(cube);
    free(wall_vs);
    free(wall_fs);
    free(door_before);
    return result;
}

/* Map 7, (20,12,W) contains both a live creature and a sourced door.
 * Render the door pass before the creature pass, as in V1's stage order. */
static int dos_live_door_creature_check(M11_GameViewState *view, uint8_t *framebuffer)
{
    DM2_V1_BootProfile *profile = view->dm2BootProfile;
    DM2_V1_GameState *game = profile ? profile->dm2_state : NULL;
    DM2_V2_LiveScene scene;
    DM2_V1_ViewportM11FrameReceipt frame = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V2_LiveWallBatch walls = {0};
    DM2_V2_LiveDoorBatch doors = {0};
    uint8_t rgb8[256][3];
    int sm, sx, sy, sd, result = 0;
    if (!game || !dm2_v1_runtime_get_party_pose(&sm, &sx, &sy, &sd)) return 0;
    dm2_v1_runtime_set_position(7, 20, 12, 3);
    game->current_level = 7;
    view->dm2State.party_x = 20;
    view->dm2State.party_y = 12;
    view->dm2State.party_dir = 3;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (view->dm2LastRuntimeFrameAccepted &&
        dm2_v1_runtime_last_m11_frame_receipt(&frame) &&
        dm2_v1_runtime_last_frame_ownership(&ownership) &&
        ownership.gdat_scene_colorkey <= 255u &&
        dm2_v2_live_scene_capture(profile, &scene) &&
        scene.doors.count && scene.creature_blits.count == 1 &&
        M11_Render_CopyIndexedPaletteRgb8(rgb8) &&
        dm2_v2_live_wall_batch_capture(&frame, &ownership,
            (const uint8_t (*)[3])rgb8, &walls) &&
        dm2_v2_live_door_batch_capture(&frame,
            (uint8_t)ownership.gdat_scene_colorkey, (const uint8_t (*)[3])rgb8,
            framebuffer + 40 * M11_FB_WIDTH, M11_FB_WIDTH, &doors) &&
        dm2_v2_gpu_live_scene_eligible_with_doors(
            &scene, &frame, &ownership, &walls, &doors))
        result = dos_live_creature_gpu_draw(profile, &scene, &walls,
            (const uint8_t (*)[3])rgb8, &doors, 0);
    if (result == 1) result = dos_live_creature_gpu_draw(profile, &scene,
        &walls, (const uint8_t (*)[3])rgb8, &doors, 1);
    dm2_v2_live_door_batch_destroy(&doors);
    dm2_v2_live_wall_batch_destroy(&walls);
    dm2_v1_runtime_set_position(sm, sx, sy, sd);
    game->current_level = sm;
    view->dm2State.party_x = sx;
    view->dm2State.party_y = sy;
    view->dm2State.party_dir = sd;
    return result;
}

static int dos_live_creature_scene_check(M11_GameViewState *view,
                                          uint8_t *framebuffer, int gpu)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    DM2_V1_BootProfile *profile = view->dm2BootProfile;
    DM2_V1_DungeonData *dungeon = profile ? profile->dungeon_data : NULL;
    DM2_V1_GameState *game = profile ? profile->dm2_state : NULL;
    int sm, sx, sy, sd, found = 0, attempts = 0;
    if (!dungeon || !game ||
        !dm2_v1_runtime_get_party_pose(&sm, &sx, &sy, &sd)) return 0;
    for (int map = 0; map < dungeon->level_count && !found && attempts < 256; ++map)
        for (int y = 0; y < dungeon->level_heights[map] && !found; ++y)
            for (int x = 0; x < dungeon->level_widths[map] && !found; ++x) {
                int first = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                if (first < 0 || dm2_v1_dungeon_find_thing_of_type(
                        dungeon, (uint16_t)first, 4, 1024) < 0) continue;
                for (int dir = 0; dir < 4 && !found; ++dir)
                    for (int distance = 1; distance <= 3 && !found; ++distance) {
                        int px = x - dx[dir] * distance;
                        int py = y - dy[dir] * distance;
                        DM2_V2_LiveScene scene;
                        DM2_V1_ViewportM11FrameReceipt frame = {0};
                        DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
                        DM2_V2_LiveWallBatch walls = {0};
                        uint8_t rgb8[256][3];
                        if (dm2_v1_dungeon_get_square_type(dungeon, map, px, py) != 1)
                            continue;
                        ++attempts;
                        dm2_v1_runtime_set_position(map, px, py, dir);
                        game->current_level = map;
                        view->dm2State.party_x = px;
                        view->dm2State.party_y = py;
                        view->dm2State.party_dir = dir;
                        M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
                        if (view->dm2LastRuntimeFrameAccepted &&
                            dm2_v1_runtime_last_m11_frame_receipt(&frame) &&
                            dm2_v1_runtime_last_frame_ownership(&ownership) &&
                            ownership.creature_gdat_blits > 0 &&
                            dm2_v2_live_scene_capture(profile, &scene) &&
                            M11_Render_CopyIndexedPaletteRgb8(rgb8) &&
                            dm2_v2_live_wall_batch_capture(&frame, &ownership,
                                (const uint8_t (*)[3])rgb8, &walls)) {
                            if (dm2_v2_gpu_live_creatures_eligible(
                                    &scene, &frame, &ownership, &walls) &&
                                (!gpu || (scene.creature_blits.count == 1 &&
                                    scene.creature_blits.blits[0].source_pass >= 0)))
                                found = gpu ? dos_live_creature_gpu_draw(
                                    profile, &scene, &walls, (const uint8_t (*)[3])rgb8, NULL, 0) : 1;
                        }
                        dm2_v2_live_wall_batch_destroy(&walls);
                    }
            }
    dm2_v1_runtime_set_position(sm, sx, sy, sd);
    game->current_level = sm;
    view->dm2State.party_x = sx;
    view->dm2State.party_y = sy;
    view->dm2State.party_dir = sd;
    if (found == 77) puts("SKIP: SDL GPU unavailable");
    else if (found) puts("PASS: authentic DM2 creature scene admitted for GPU composition");
    else fprintf(stderr, "FAIL: no eligible creature scene in %d poses\n", attempts);
    return found;
}
#endif

static int dos_new_game_v2_live_wall_batch_check(
    M11_GameViewState *view, uint8_t *framebuffer, int sample_gpu)
{
    DM2_V2_LiveScene scene;
    DM2_V1_ViewportM11FrameReceipt frame = {0}, next = {0}, stale;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V2_LiveWallBatch batch = {0}, rejected = {0};
    DM2_V2_LiveWallBatchCache cache = {0};
    const DM2_V2_WallMaterialSnapshot *cached_first = NULL;
    const DM2_V2_WallMaterialSnapshot *cached_panels[
        DM2_V2_LIVE_WALL_BATCH_MAX] = {0};
    uint32_t cached_rgb8_hash = 0u;
    DM2_V2_SceneWallBindings bindings = {0};
    uint8_t rgb8[256][3];
    uint32_t hashes[DM2_V2_LIVE_WALL_BATCH_MAX] = {0};
    int last_pass = -1, mapped = 0, unresolved = 0, ok = 0, reused = -1;
#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    (void)sample_gpu;
#endif
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&frame) ||
        !dm2_v1_runtime_last_frame_ownership(&ownership) ||
        !M11_Render_CopyIndexedPaletteRgb8(rgb8) ||
        !dm2_v2_live_wall_batch_capture(&frame, &ownership, rgb8, &batch) ||
        batch.count != 11u ||
        batch.mask != ownership.wall_source_cell_consumed_mask ||
        batch.frame_generation != frame.frame_generation ||
        batch.map_load_token != frame.map_load_token ||
        batch.palette_hash != frame.palette_hash ||
        batch.wall_plan_hash != frame.wall_material_plan_hash) goto done;
    if (!dm2_v2_live_scene_capture(
            (DM2_V1_BootProfile *)view->dm2BootProfile, &scene) ||
        !batch.pose_valid || batch.map != scene.cells.map ||
        scene.creature_blits.generation != frame.frame_generation ||
        scene.creature_blits.count != ownership.creature_gdat_blits ||
        scene.creature_blits.map != scene.cells.map ||
        scene.creature_blits.x != scene.cells.party_x ||
        scene.creature_blits.y != scene.cells.party_y ||
        scene.creature_blits.direction != scene.cells.party_dir ||
        !dm2_v2_live_scene_has_no_creatures(&scene, &frame) ||
        batch.party_x != scene.cells.party_x ||
        batch.party_y != scene.cells.party_y ||
        batch.party_dir != scene.cells.party_dir ||
        !dm2_v2_scene_bind_wall_panels(
            &scene.cells, &scene.mesh, &batch, &bindings) ||
        bindings.source_hash != scene.cells.source_hash ||
        bindings.wall_plan_hash != batch.wall_plan_hash) goto done;
    ++scene.creature_blits.count;
    if (dm2_v2_live_scene_has_no_creatures(&scene, &frame)) goto done;
    --scene.creature_blits.count;
    {
        int bound = 0;
        for (unsigned i = 0u; i < bindings.count; ++i)
            for (unsigned face = 0u; face < 6u; ++face)
                bound += bindings.panel_index[i][face] >= 0;
        if (bound != 6) goto done;
    }
    ++batch.party_x;
    if (dm2_v2_scene_bind_wall_panels(
            &scene.cells, &scene.mesh, &batch, &bindings)) goto done;
    --batch.party_x;
    for (unsigned i = 0u; i < batch.count; ++i) {
        const DM2_V2_WallMaterialSnapshot *panel = batch.panels[i];
        DM2_V1_RuntimeWallPanelIdentity identity = {0};
        int pass;
        const DM2_V2_SceneCell *owner = panel ?
            dm2_v2_scene_wall_cell_for_skproject(
                &scene.cells, panel->skproject_cell) : NULL;
        /* Six DOS panels belong to the captured 3x5 view; the other five
         * use SKProject side cells beyond this geometry window. */
        switch (panel ? panel->skproject_cell : 99u) {
        case 12u: case 7u: case 4u: case 1u:
            if (!owner || owner->map_x != 0) goto done;
            ++mapped;
            break;
        case 13u: case 5u:
            if (!owner || owner->map_x != 2) goto done;
            ++mapped;
            break;
        case 19u: case 17u: case 14u: case 15u: case 9u:
            if (owner) goto done;
            ++unresolved;
            break;
        default:
            goto done;
        }
        if (!panel || !panel->rgba || !panel->rgba_size ||
            panel->rgb8_hash != batch.rgb8_hash ||
            !(batch.mask & (UINT32_C(1) << panel->skproject_cell)))
            goto done;
        if (!dm2_v1_runtime_last_wall_panel_identity(
                &frame, panel->skproject_cell, &identity) ||
            identity.frame_generation != frame.frame_generation ||
            identity.frame_wall_plan_hash != frame.wall_material_plan_hash ||
            identity.frame_map_load_token != frame.map_load_token ||
            identity.frame_palette_hash != frame.palette_hash ||
            identity.pixel_count != (size_t)panel->width * panel->height ||
            identity.command.pixels || identity.command.material_source_bytes ||
            identity.command.decoded_hash != panel->decoded_hash ||
            identity.command.palette_hash != panel->palette_hash ||
            identity.command.geometry_hash != panel->geometry_hash ||
            identity.command.field != panel->field ||
            identity.command.mirror_flip != panel->mirror_flip) goto done;
        pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
            panel->skproject_cell);
        if (pass <= last_pass) goto done;
        last_pass = pass;
        hashes[i] = dos_v2_wall_rgba_hash(panel->rgba, panel->rgba_size);
    }
    if (mapped != 6 || unresolved != 5) goto done;
    if (!dm2_v2_live_wall_batch_cache_capture(
            &cache, &frame, &ownership, rgb8, &reused) || reused ||
        cache.rebuild_count != 1u || cache.reuse_count ||
        cache.batch.count != batch.count ||
        cache.batch.mask != batch.mask) goto done;
    cached_first = cache.batch.panels[0];
    cached_rgb8_hash = cache.batch.rgb8_hash;
    for (unsigned i = 0u; i < cache.batch.count; ++i)
        cached_panels[i] = cache.batch.panels[i];
    if (!cached_first ||
        dos_v2_wall_rgba_hash(cached_first->rgba,
            cached_first->rgba_size) != hashes[0]) goto done;
    if (dm2_v2_live_wall_batch_capture(&frame, &ownership, rgb8, &batch) ||
        batch.count != 11u) goto done;
    stale = frame;
    stale.wall_material_plan_hash ^= 1u;
    if (dm2_v2_live_wall_batch_capture(&stale, &ownership, rgb8,
            &rejected) || rejected.count ||
        dm2_v1_runtime_last_wall_panel_identity(
            &stale, batch.panels[0]->skproject_cell,
            &(DM2_V1_RuntimeWallPanelIdentity){0})) goto done;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&next) ||
        !dm2_v1_runtime_last_frame_ownership(&ownership) ||
        next.frame_generation == frame.frame_generation ||
        dm2_v2_live_wall_batch_capture(&frame, &ownership, rgb8,
            &rejected) || rejected.count ||
        dm2_v1_runtime_last_wall_panel_identity(
            &frame, batch.panels[0]->skproject_cell,
            &(DM2_V1_RuntimeWallPanelIdentity){0})) goto done;
    if (!dm2_v2_live_wall_batch_cache_capture(
            &cache, &next, &ownership, rgb8, &reused) || !reused ||
        cache.reuse_count != 1u || cache.rebuild_count != 1u ||
        cache.batch.frame_generation != next.frame_generation ||
        cache.batch.panels[0] != cached_first) goto done;
    for (unsigned i = 0u; i < cache.batch.count; ++i)
        if (cache.batch.panels[i] != cached_panels[i]) goto done;
    rgb8[0][0] ^= 1u;
    if (!dm2_v2_live_wall_batch_cache_capture(
            &cache, &next, &ownership, rgb8, &reused) || reused ||
        cache.rebuild_count != 2u || cache.batch.rgb8_hash ==
            cached_rgb8_hash) goto done;
    rgb8[0][0] ^= 1u;
    ownership.gdat_scene_colorkey ^= 1u;
    if (!dm2_v2_live_wall_batch_cache_capture(
            &cache, &next, &ownership, rgb8, &reused) || reused ||
        cache.rebuild_count != 3u ||
        cache.batch.panels[0]->color_key !=
            ownership.gdat_scene_colorkey) goto done;
    ownership.gdat_scene_colorkey ^= 1u;
    if (dm2_v2_live_wall_batch_cache_capture(
            &cache, &frame, &ownership, rgb8, &reused) ||
        cache.batch.count) goto done;
    for (unsigned i = 0u; i < batch.count; ++i)
        if (!batch.panels[i] ||
            dos_v2_wall_rgba_hash(batch.panels[i]->rgba,
                batch.panels[i]->rgba_size) != hashes[i]) goto done;
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    if (sample_gpu) {
        SDL_GPUDevice *device = NULL;
        int gpu_ok = 0;
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            ok = 77;
            goto done;
        }
        device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
        if (device) {
            gpu_ok = dm2_v2_gpu_wall_composite_check(device,
                (const DM2_V2_WallMaterialSnapshot *const *)batch.panels,
                batch.count);
            SDL_WaitForGPUIdle(device);
            SDL_DestroyGPUDevice(device);
        } else ok = 77;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        if (!gpu_ok) goto done;
    }
#endif
    ok = 1;
done:
    dm2_v2_live_wall_batch_cache_destroy(&cache);
    dm2_v2_live_wall_batch_destroy(&rejected);
    dm2_v2_live_wall_batch_destroy(&batch);
    if (ok == 1) puts(sample_gpu ?
        "PASS: accepted DOS wall batch survives next frame and GPU composite" :
        "PASS: accepted DOS wall batch survives next frame");
    return ok;
}

static int dos_new_game_action_hand_click_check(
    M11_GameViewState *view, uint8_t *framebuffer)
{
    DM2_V1_DungeonInputOwner owner;
    DM2_V1_DungeonInputReceipt route;
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view->dm2BootProfile;
    uint8_t before[M11_FB_WIDTH * M11_FB_HEIGHT];
    int changed = 0;
    if (!profile || !dm2_v1_dungeon_input_owner_init(
            &owner, profile->graphics_md5) ||
        !dm2_v1_dungeon_input_owner_route(&owner, 239, 50,
            DM1_V1_MOUSE_MASK_LEFT_PC34, NULL, NULL, &route) ||
        !route.accepted || route.event_index != 116u)
        return 0;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        dm2_v1_runtime_get_active_champion_index() >= 0) return 0;
    memcpy(before, framebuffer, sizeof(before));
    if (M11_GameView_HandlePointerButton(view, 239, 50,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_active_champion_index() != 0 ||
        !dm2_v1_runtime_active_hand_panel_visible()) return 0;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted) return 0;
    for (int y = 40; y < 106; ++y)
        for (int x = 229; x < 320; ++x)
            changed += before[y * M11_FB_WIDTH + x] !=
                       framebuffer[y * M11_FB_WIDTH + x];
    if (changed < 16 || memcmp(before + 40 * M11_FB_WIDTH,
            framebuffer + 40 * M11_FB_WIDTH, 224u) != 0) return 0;
    return 1;
}

/* SKProject skevents.cpp::DM2_PUSH_PULL_RIGID_BODY (467-581) handles
 * command 4 after the arrow-2 click. The mounted DB4 and its tile chains
 * come from retail New Game data; only the party pose changes in memory. */
static int dos_new_game_command4_pull_check(M11_GameViewState *view,
                                            uint8_t *framebuffer)
{
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_BootExpandedRectReceipt scene;
    DM2_V1_InterfaceRect arrow;
    DM2_V1_RuntimeViewportClickReceipt hit;
    DM2_V1_RuntimeCreatureRecordReceipt body;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    uint8_t chain_before[8192], chain_after[8192];
    int chain_count_before = 0, chain_count_after = 0;
    int source_contains = 0, destination_contains = 0;
    int16_t handle = DM2_V1_RECORD_HANDLE_NULL;
    int center_x = -1, center_y = -1;
    if (!view || !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile) ||
        !(dungeon = (DM2_V1_DungeonData *)profile->dungeon_data) ||
        !dm2_v1_runtime_query_creature_at(3, 19, 7, &handle) ||
        (uint16_t)handle != 0x1113u ||
        !dm2_v1_runtime_creature_record_receipt(handle, &body) ||
        body.creature_type != 22u ||
        !dm2_v1_runtime_tile_chain_mirrors_complete(
            3, 19, 7, handle, &source_contains) || !source_contains ||
        !dm2_v1_runtime_tile_chain_mirrors_complete(
            3, 18, 7, handle, &destination_contains) ||
        destination_contains ||
        !dos_push_pull_two_cell_membership(
            dungeon, 3, 19, 7, 18, 7, chain_before,
            &chain_count_before) ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            profile, 7u, &scene) || !scene.valid)
        return 0;
    dm2_v1_runtime_set_position(3, 18, 7, 1);
    view->dm2State.party_x = 18;
    view->dm2State.party_y = 7;
    view->dm2State.party_dir = 1;
    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_before)) return 0;
    for (int y = 0; y < M11_FB_HEIGHT && center_x < 0; ++y) {
        for (int x = 0; x < M11_FB_WIDTH; ++x) {
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 5 &&
                hit.view_slot == 3 && hit.map_x == 19 && hit.map_y == 7 &&
                hit.orientation == 0) {
                center_x = x;
                center_y = y;
                break;
            }
        }
    }
    if (center_x < 0 || M11_GameView_HandlePointerButton(
            view, center_x, center_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || !dm2_v1_runtime_push_pull_active())
        return 0;
    (void)M11_GameView_HandlePointerMove(
        view, scene.rect.x + 210, scene.rect.y + 120);
    if (!dm2_v1_runtime_push_pull_has_selected_arrow() ||
        dm2_v1_runtime_push_pull_selected_arrow() != 2 ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 42u, 29, 23, &arrow) || arrow.w <= 0 || arrow.h <= 0 ||
        M11_GameView_HandlePointerButton(
            view, arrow.x + arrow.w / 2, arrow.y + arrow.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        return 0;
    {
        int16_t source = DM2_V1_RECORD_HANDLE_NULL;
        int16_t destination = DM2_V1_RECORD_HANDLE_NULL;
        if (!dm2_v1_runtime_query_creature_at(3, 19, 7, &source) ||
            !dm2_v1_runtime_query_creature_at(3, 18, 7, &destination) ||
            source != handle || destination == handle ||
            dm2_v1_runtime_get_party_x() != 18 ||
            dm2_v1_runtime_get_party_y() != 7)
            return 0;
    }
    dm2_v1_runtime_tick();
    {
        int16_t source = DM2_V1_RECORD_HANDLE_NULL;
        int16_t destination = DM2_V1_RECORD_HANDLE_NULL;
        if (!dm2_v1_runtime_query_creature_at(3, 19, 7, &source) ||
            !dm2_v1_runtime_query_creature_at(3, 18, 7, &destination) ||
            source != DM2_V1_RECORD_HANDLE_NULL || destination != handle ||
            dm2_v1_runtime_get_party_x() != 18 ||
            dm2_v1_runtime_get_party_y() != 8 ||
            !dm2_v1_runtime_tile_chain_mirrors_complete(
                3, 19, 7, handle, &source_contains) || source_contains ||
            !dm2_v1_runtime_tile_chain_mirrors_complete(
                3, 18, 7, handle, &destination_contains) ||
            !destination_contains ||
            !dos_push_pull_two_cell_membership(
                dungeon, 3, 19, 7, 18, 7, chain_after,
                &chain_count_after) ||
            chain_count_before != chain_count_after ||
            memcmp(chain_before, chain_after, sizeof(chain_before)) != 0 ||
            !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
            hero_after.cur_stamina >= hero_before.cur_stamina)
            return 0;
    }
    puts("PASS: authentic New Game command-4 pull moves DB4 and party with conserved chains and stamina cost");
    return 1;
}

#if defined(FIRESTAFF_DM2_RUNTIME_TESTING)
extern int dm2_v1_runtime_test_seed_pending_push_pull(int16_t ticks);

/* The retail New Game world supplies the body and tile chains. Only the
 * pending countdown is seeded, so this does not verify the pointer/lift path. */
static int dos_new_game_sleep_pending_push_pull_check(void)
{
    int16_t source = DM2_V1_RECORD_HANDLE_NULL;
    int16_t destination = DM2_V1_RECORD_HANDLE_NULL;
    DM2_V1_RuntimeCreatureRecordReceipt body;
    dm2_v1_runtime_set_position(11, 7, 10, 1);
    if (!dm2_v1_runtime_query_creature_at(11, 8, 10, &source) ||
        source == DM2_V1_RECORD_HANDLE_NULL ||
        !dm2_v1_runtime_creature_record_receipt(source, &body) ||
        body.creature_type != 22u ||
        !dm2_v1_runtime_query_creature_at(11, 8, 9, &destination) ||
        destination != DM2_V1_RECORD_HANDLE_NULL ||
        !dm2_v1_runtime_test_seed_pending_push_pull(3)) return 0;
    const int16_t original = source;
    dm2_v1_runtime_set_sleeping(1);
    if (!dm2_v1_runtime_is_sleeping()) return 0;
    for (int tick = 0; tick < 5; ++tick) {
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_query_creature_at(11, 8, 10, &source) ||
            !dm2_v1_runtime_query_creature_at(11, 8, 9, &destination) ||
            source != original || destination != DM2_V1_RECORD_HANDLE_NULL ||
            dm2_v1_runtime_get_party_x() != 7 ||
            dm2_v1_runtime_get_party_y() != 10 ||
            dm2_v1_runtime_get_party_dir() != 1) {
            fputs("FAIL: sleep advanced pending push/pull\n", stderr);
            dm2_v1_runtime_set_sleeping(0);
            return 0;
        }
    }
    dm2_v1_runtime_set_sleeping(0);
    for (int tick = 0; tick < 2; ++tick) {
        dm2_v1_runtime_tick();
        if (dm2_v1_runtime_get_party_x() != 7 ||
            dm2_v1_runtime_get_party_y() != 10) return 0;
    }
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_query_creature_at(11, 8, 10, &source) ||
        !dm2_v1_runtime_query_creature_at(11, 8, 9, &destination) ||
        source != DM2_V1_RECORD_HANDLE_NULL || destination != original ||
        dm2_v1_runtime_get_party_x() != 8 || dm2_v1_runtime_get_party_y() != 10) {
        fputs("FAIL: pending push/pull did not resume after wake\n", stderr);
        return 0;
    }
    puts("PASS: seeded retail push/pull waits through sleep and resumes after wake");
    return 1;
}
#endif

/* Probe an unmodified mounted-dungeon creature from the normal New Game
 * session. The party pose is local to this process; no campaign route is
 * implied. A side-zone hit cannot arm SKProject's C080 push/pull path. */
static int dos_new_game_push_pull_target_check(M11_GameViewState *view,
                                               uint8_t *framebuffer)
{
    DM2_V1_RuntimeViewportClickReceipt hit;
    DM2_V1_RuntimeCreatureRecordReceipt body;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before;
    DM2_V1_BootProfile *profile;
    DM2_V1_InterfaceRect arrow_rect;
    DM2_V1_DungeonData *dungeon;
    int16_t handle = DM2_V1_RECORD_HANDLE_NULL;
    const int target_x = 8, target_y = 10;
    int source_contains = 0, destination_contains = 0;
    int chain_count_before = 0, chain_count_after = 0;
    uint8_t chain_before[8192], chain_after[8192];
    if (!view || !view->dm2BootProfile ||
        !dm2_v1_runtime_query_creature_at(11, target_x, target_y, &handle) ||
        handle == DM2_V1_RECORD_HANDLE_NULL ||
        !dm2_v1_runtime_creature_record_receipt(handle, &body) ||
        body.creature_type != 22u) {
        fputs("FAIL: mounted New Game pushable body is absent\n", stderr);
        return 0;
    }
    dm2_v1_runtime_set_position(11, 7, 10, 1);
    view->dm2State.party_x = 7;
    view->dm2State.party_y = 10;
    view->dm2State.party_dir = 1;
    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view->dm2LastRuntimeFrameAccepted) return 0;
    profile = (DM2_V1_BootProfile *)view->dm2BootProfile;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    if (!dungeon ||
        !dm2_v1_runtime_tile_chain_mirrors_complete(
            11, 8, 10, handle, &source_contains) || !source_contains ||
        !dm2_v1_runtime_tile_chain_mirrors_complete(
            11, 8, 9, handle, &destination_contains) ||
        destination_contains ||
        !dos_push_pull_two_cell_membership(
            dungeon, 11, 8, 10, 8, 9, chain_before,
            &chain_count_before) ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_before)) return 0;
    for (int y = 0; y < M11_FB_HEIGHT; ++y) {
        for (int x = 0; x < M11_FB_WIDTH; ++x) {
            if (!dm2_v1_runtime_route_viewport_click(x, y, &hit) ||
                !hit.accepted || hit.target_kind != 5 ||
                hit.view_slot != 3 || hit.map_x != target_x ||
                hit.map_y != target_y || hit.orientation != 0)
                continue;
            if (M11_GameView_HandlePointerButton(
                    view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                !dm2_v1_runtime_push_pull_active()) return 0;
            {
                DM2_V1_BootExpandedRectReceipt scene;
                static const int px[6] = {10, 210, 210, 160, 100, 100};
                static const int py[6] = {10, 100, 120, 120, 120, 100};
                if (!dm2_v1_boot_query_expanded_rect_receipt(
                        (DM2_V1_BootProfile *)view->dm2BootProfile,
                        7u, &scene) || !scene.valid) return 0;
                for (int arrow = 0; arrow < 6; ++arrow) {
                    (void)M11_GameView_HandlePointerMove(
                        view, scene.rect.x + px[arrow],
                        scene.rect.y + py[arrow]);
                    if (arrow != 5) {
                        DM2_V1_RuntimeSourceHeroStateReceipt hero_now;
                        int16_t source = DM2_V1_RECORD_HANDLE_NULL;
                        int16_t destination = DM2_V1_RECORD_HANDLE_NULL;
                        if (!dm2_v1_runtime_push_pull_active() ||
                            dm2_v1_runtime_push_pull_has_selected_arrow() ||
                            !dm2_v1_runtime_query_creature_at(
                                11, 8, 10, &source) || source != handle ||
                            !dm2_v1_runtime_query_creature_at(
                                11, 8, 9, &destination) ||
                            destination == handle ||
                            dm2_v1_runtime_get_party_x() != 7 ||
                            dm2_v1_runtime_get_party_y() != 10 ||
                            !dm2_v1_runtime_get_source_hero_state(
                                0, &hero_now) ||
                            hero_now.cur_stamina != hero_before.cur_stamina)
                            return 0;
                    } else if (!dm2_v1_runtime_push_pull_has_selected_arrow() ||
                               dm2_v1_runtime_push_pull_selected_arrow() != 5)
                        return 0;
                }
            }
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, 45u, 29, 23, &arrow_rect) ||
                arrow_rect.w <= 0 || arrow_rect.h <= 0 ||
                M11_GameView_HandlePointerButton(
                    view, arrow_rect.x + arrow_rect.w / 2,
                    arrow_rect.y + arrow_rect.h / 2,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
                return 0;
            for (int tick = 0; tick < 64; ++tick) {
                int16_t source = DM2_V1_RECORD_HANDLE_NULL;
                int16_t destination = DM2_V1_RECORD_HANDLE_NULL;
                if (!dm2_v1_runtime_query_creature_at(11, 8, 10, &source) ||
                    !dm2_v1_runtime_query_creature_at(11, 8, 9, &destination))
                    return 0;
                if (source == DM2_V1_RECORD_HANDLE_NULL &&
                    destination == handle) {
                    DM2_V1_RuntimeSourceHeroStateReceipt hero_after;
                    if (dm2_v1_runtime_get_party_x() != 8 ||
                        dm2_v1_runtime_get_party_y() != 10 ||
                        !dm2_v1_runtime_tile_chain_mirrors_complete(
                            11, 8, 10, handle, &source_contains) ||
                        source_contains ||
                        !dm2_v1_runtime_tile_chain_mirrors_complete(
                            11, 8, 9, handle, &destination_contains) ||
                        !destination_contains ||
                        !dos_push_pull_two_cell_membership(
                            dungeon, 11, 8, 10, 8, 9, chain_after,
                            &chain_count_after) ||
                        chain_count_after != chain_count_before ||
                        memcmp(chain_before, chain_after,
                               sizeof(chain_before)) != 0 ||
                        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
                        hero_after.cur_stamina >= hero_before.cur_stamina)
                        return 0;
                    printf("PASS: authentic New Game DB4 moved after %d ticks with party, chains and stamina\n", tick);
                    return 1;
                }
                if (source != handle ||
                    dm2_v1_runtime_get_party_x() != 7 ||
                    dm2_v1_runtime_get_party_y() != 10) return 0;
                dm2_v1_runtime_tick();
            }
            fputs("FAIL: New Game push/pull did not commit within 64 ticks\n",
                  stderr);
            return 0;
        }
    }
    fputs("FAIL: mounted New Game creature has no opaque center-zone hit\n",
          stderr);
    return 0;
}

static int dos_push_pull_two_cell_membership(
    const DM2_V1_DungeonData *dungeon, int map,
    int from_x, int from_y, int to_x, int to_y,
    uint8_t membership[8192], int *out_count)
{
    const int cell_x[2] = {from_x, to_x};
    const int cell_y[2] = {from_y, to_y};
    int count = 0;
    if (!dungeon || !membership || !out_count) return 0;
    memset(membership, 0, 8192);
    *out_count = 0;
    for (int cell = 0; cell < 2; ++cell) {
        int16_t current = (int16_t)dm2_v1_dungeon_get_first_thing(
            dungeon, map, cell_x[cell], cell_y[cell]);
        while (current != DM2_V1_RECORD_HANDLE_END &&
               current != DM2_V1_RECORD_HANDLE_NULL) {
            const uint8_t *record;
            int record_size = 0;
            uint16_t index = (uint16_t)current;
            uint8_t bit = (uint8_t)(1u << (index & 7u));
            if ((membership[index >> 3] & bit) ||
                !(record = dm2_v1_dungeon_get_thing_record(
                    dungeon, index, NULL, NULL, &record_size)) ||
                record_size < 2)
                return 0;
            membership[index >> 3] |= bit;
            ++count;
            current = (int16_t)dm2_v1_dungeon_read_record_u16(
                dungeon, record);
        }
    }
    *out_count = count;
    return 1;
}

/* End-to-end DOS push/pull check using authentic SKSAVE0 dungeon and DB4
 * records. Test-only pose, stats and hand-clear edits stay in this process;
 * the archive and user save are read-only. A rendered source viewport target
 * and retail HUD arrow click commit the transaction. */
static int dos_push_pull_real_media_check(M11_GameViewState *view,
                                         const char *archive,
                                         uint8_t *framebuffer,
                                         int requested_arrow,
                                         int expect_blocked,
                                         int stale_pose,
                                         int pull_fixture,
                                         int expect_move_blocked,
                                         int failed_lift_fixture,
                                         int speed_aura_fixture)
{
    DM2_V1_BootProfile *profile;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate = NULL;
    DM2_V1_BootExpandedRectReceipt scene;
    DM2_V1_RuntimeViewportClickReceipt target;
    DM2_V1_RuntimeSourceHeroStateReceipt before[DM2_MAX_HEROES];
    DM2_V1_RuntimeCreatureRecordReceipt creature_receipt;
    DM2_V1_ViewportM11FrameReceipt frame_receipt;
    DM2_V1_RuntimeCreatureRenderReceipt last_creature;
    int16_t max_stamina[DM2_MAX_HEROES] = {0, 0, 0, 0};
    DM2_V1_DungeonData *dungeon;
    char save_path[1024];
    static const int8_t push_offset[6] = {0, 1, 2, 2, 2, -1};
    static const int8_t command_for_arrow[6] = {3, 3, 4, 5, 6, 3};
    static const int8_t dx[4] = {0, 1, 0, -1};
    static const int8_t dy[4] = {-1, 0, 1, 0};
    static const int pointer_x[6] = {10, 210, 210, 160, 100, 100};
    /* RECT_7 starts at screen y=40. Bottom sectors need local y>=115 but
     * must remain inside the 200-pixel screen; local y=160 falls offscreen. */
    static const int pointer_y[6] = {10, 100, 120, 120, 120, 100};
    int party_count, target_x = 7, target_y = 10;
    int fixture_dir = pull_fixture ? 1 : 2;
    int party_start_x = pull_fixture ? 6 : 7;
    int party_start_y = pull_fixture ? 10 : 9;
    int destination_x, destination_y, push_dir;
    int test_leader;
    int16_t creature_before = DM2_V1_RECORD_HANDLE_NULL;
    int target_screen_x = -1, target_screen_y = -1;
    int click_hits = 0, creature_hits = 0;
    int16_t destination_before = DM2_V1_RECORD_HANDLE_NULL;
    uint8_t chain_before[8192], chain_after[8192];
    int chain_count_before = 0, chain_count_after = 0;
    int source_contains = 0, destination_contains = 0;
    int verify_chain = ((requested_arrow == 1 && !pull_fixture) ||
        ((requested_arrow == 3 || requested_arrow == 4) && pull_fixture)) &&
        !expect_blocked && !stale_pose && !failed_lift_fixture;
    M11_GameInputResult target_click_result = M11_GAME_INPUT_IGNORED;
    uint16_t pc_parent_event = 0u;

    memset(&scene, 0, sizeof(scene));
    memset(&creature_receipt, 0, sizeof(creature_receipt));

    if (!view || !archive || !framebuffer ||
        snprintf(save_path, sizeof(save_path), "%s::data/sksave0.dat",
                 archive) >= (int)sizeof(save_path) ||
        !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile)) {
        fprintf(stderr, "push/pull missing launch state: view=%p archive=%p framebuffer=%p profile=%p\n",
                (void *)view, (const void *)archive, (void *)framebuffer,
                view ? view->dm2BootProfile : NULL);
        return 0;
    }
    memset(&launch, 0, sizeof(launch));
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path) ||
        !(candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
              profile->game_load_runtime_session_candidate)) {
        fprintf(stderr, "push/pull setup candidate failed: map=%d pose=%u,%u heroes=%d\n",
                candidate ? candidate->current_map : -1,
                candidate ? candidate->source_party_x : 0,
                candidate ? candidate->source_party_y : 0,
                candidate ? candidate->party.heros_in_party : 0);
        return 0;
    }
    if (candidate->current_map != 11 || candidate->source_party_x != 15 ||
        candidate->source_party_y != 2 || candidate->party.heros_in_party < 1) {
        fprintf(stderr, "push/pull setup candidate failed: map=%d pose=%u,%u heroes=%d\n",
                candidate ? candidate->current_map : -1,
                candidate ? candidate->source_party_x : 0,
                candidate ? candidate->source_party_y : 0,
                candidate ? candidate->party.heros_in_party : 0);
        return 0;
    }
    /* The corrected SKSAVE0 decoder leaves this tile empty. The older
     * push/pull fixture attributed a DB4 body to it from an invalid save
     * decode; do not report its former assertions as a passing path. */
    if ((uint16_t)dm2_v1_dungeon_get_first_thing(
            &candidate->dungeon, 11, target_x, target_y) ==
            (uint16_t)DM2_V1_RECORD_HANDLE_END) {
        fputs("SKIP: corrected DOS SKSAVE0 has no DB4 body at the push/pull fixture tile\n",
              stderr);
        return 77;
    }
    party_count = candidate->party.heros_in_party;
    /* A separate in-memory seed reaches the nonzero RAND16 admission path
     * in SKProject skmove.cpp:805-905 while retaining the saved DB4 world. */
    if (failed_lift_fixture) candidate->source_random_seed = 4u;
    for (int h = 0; h < party_count; ++h) {
        DM2_V1_Hero *hero = &candidate->party.hero[h];
        hero->ability[DM2_ABILITY_STRENGTH][0] = 0;
        hero->eability[DM2_ABILITY_STRENGTH] = 0;
        hero->ench_power = 0;
        hero->ench_aura = 0;
        hero->curStamina = failed_lift_fixture
            ? hero->maxStamina / 16 + 1 : hero->maxStamina;
        max_stamina[h] = hero->maxStamina;
    }
    if (speed_aura_fixture) {
        candidate->party.hero[0].skill[0][3] = 65536;
        candidate->party.hero[0].curMP = 999;
        candidate->party.hero[0].maxMP = 999;
    }
    if (!dm2_v1_boot_commit_sksave_resume_session(profile)) {
        fputs("push/pull setup candidate commit failed\n", stderr);
        return 0;
    }
    /* SKSAVE0 resumes with an object in the active hand. C080 requires an
     * empty hand before the rigid-body transaction can arm. */
    if (dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0) {
        fputs("push/pull setup could not clear the test hand\n", stderr);
        return 0;
    }
    if (speed_aura_fixture) {
        const uint8_t runes[] = {
            DM2_RUNE_YA, DM2_RUNE_OH, DM2_RUNE_IR, DM2_RUNE_ROS, 0};
        DM2_V1_RuntimeSpellCastReceipt cast = {0};
        uint8_t aura = 0u;
        if (!dm2_v1_runtime_activate_action_hand(0, 0) ||
            !dm2_v1_runtime_set_spell_runes(0, runes, 4) ||
            !dm2_v1_runtime_cast_spell_player(0, 0, &cast) ||
            !cast.valid || !cast.applied || !cast.cast.cast_success ||
            cast.cast.spell_index != 11 ||
            !dm2_v1_runtime_get_source_aura_of_speed(&aura) || aura == 0u ||
            aura != cast.aura_of_speed_after) {
            fputs("push/pull Aura of Speed cast failed\n", stderr);
            return 0;
        }
    }
    {
        DM2_V1_SessionState session;
        if (!dm2_v1_runtime_get_session_snapshot(&session) ||
            session.champion_count == 0 ||
            session.leader_index >= session.champion_count) {
            fputs("push/pull fixture has no active leader\n", stderr);
            return 0;
        }
        test_leader = session.leader_index;
    }
    /* The authentic save has no simple walk route to the known movable DB4
     * body. Keep its saved DB4/dungeon records, but place the party in the
     * adjacent source-valid tile solely as an isolated runtime interaction
     * fixture. This does not claim that the campaign route is tested. */
    dm2_v1_runtime_set_position(11, party_start_x, party_start_y, fixture_dir);
    view->dm2State.party_x = party_start_x;
    view->dm2State.party_y = party_start_y;
    view->dm2State.party_dir = fixture_dir;
    view->dm2State.startup_menu_active = 0;
    view->dm2State.level_loaded = 1;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    if (!dungeon || !dm2_v1_boot_query_expanded_rect_receipt(
            profile, 7u, &scene) || !scene.valid || scene.rect.w != 224 ||
        scene.rect.h != 136 ||
        !dm2_v1_runtime_query_creature_at(11, target_x, target_y,
                                          &creature_before) ||
        creature_before == DM2_V1_RECORD_HANDLE_NULL ||
        !dm2_v1_runtime_creature_record_receipt(creature_before,
                                                 &creature_receipt) ||
        creature_receipt.creature_type != 22u) {
        fprintf(stderr, "push/pull scene/body setup failed: dungeon=%p scene=%d rect=%d,%d creature=%d type=%u\n",
                (void *)dungeon, scene.valid, scene.rect.w, scene.rect.h,
                creature_before, creature_receipt.creature_type);
        return 0;
    }

    if (dm2_v1_runtime_get_party_x() != party_start_x ||
        dm2_v1_runtime_get_party_y() != party_start_y ||
        dm2_v1_runtime_get_party_dir() != fixture_dir) {
        fputs("push/pull fixture party pose was not admitted\n", stderr);
        return 0;
    }

    for (int h = 0; h < party_count; ++h)
        if (!dm2_v1_runtime_get_source_hero_state((uint8_t)h, &before[h])) {
            fprintf(stderr, "push/pull could not read hero %d before click\n", h);
            return 0;
        }

    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&frame_receipt, 0, sizeof(frame_receipt));
    (void)dm2_v1_runtime_last_m11_frame_receipt(&frame_receipt);
    memset(&last_creature, 0, sizeof(last_creature));
    (void)dm2_v1_runtime_last_creature_render_receipt(&last_creature);
    target_screen_x = target_screen_y = -1;
    for (int sy = 0; sy < M11_FB_HEIGHT && target_screen_x < 0; ++sy) {
        for (int sx = 0; sx < M11_FB_WIDTH; ++sx) {
            if (!dm2_v1_runtime_route_viewport_click(sx, sy, &target) ||
                !target.accepted)
                continue;
            ++click_hits;
            if (target.target_kind == 5) {
                ++creature_hits;
                if (creature_hits <= 8)
                    fprintf(stderr, "push/pull viewport creature hit: map=%d,%d id=%d slot=%d rect=%d,%d,%d,%d\n",
                            target.map_x, target.map_y, target.object_id,
                            target.view_slot, target.rect.x, target.rect.y,
                            target.rect.w, target.rect.h);
            }
            if (target.target_kind != 5 || target.view_slot != 3 ||
                target.map_x != target_x || target.map_y != target_y ||
                target.orientation != 0)
                continue;
            /* CLICK_VWPT accepts only opaque sprite pixels, not the
             * bounding rectangle centre. Retain the hit that passed the
             * source mask while scanning. */
            target_screen_x = sx;
            target_screen_y = sy;
            break;
        }
    }
    if (target_screen_x >= 0 && target_screen_y >= 0) {
        DM2_V1_DungeonInputOwner input_owner;
        DM2_V1_DungeonInputReceipt input_receipt;
        memset(&input_owner, 0, sizeof(input_owner));
        memset(&input_receipt, 0, sizeof(input_receipt));
        if (dm2_v1_dungeon_input_owner_init(
                &input_owner, profile->graphics_md5) &&
            dm2_v1_dungeon_input_owner_route_pc_view(
                &input_owner, DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT,
                (int16_t)target_screen_x, (int16_t)target_screen_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34, NULL, NULL, &input_receipt))
            pc_parent_event = input_receipt.event_index;
        target_click_result = M11_GameView_HandlePointerButton(
            view, target_screen_x, target_screen_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
    }
    if (target_screen_x < 0 || target_screen_y < 0 ||
        target_click_result != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_push_pull_active())
    {
        fprintf(stderr, "push/pull front hitbox not armed at %d,%d click_result=%d parent=%u view_active=%d source_kind=%d for creature %d,%d kind=%d slot=%d accepted=%d orientation=%d hits=%d creature_hits=%d frame=%d source=%d creature_plan=%d/%d/%d last_creature=%d:%d,%d type=%d depth=%d dst=%d,%d,%d,%d\n",
                target_screen_x, target_screen_y, target_click_result,
                pc_parent_event,
                view->active, view->sourceKind,
                target.map_x, target.map_y,
                target.target_kind, target.view_slot, target.accepted,
                target.orientation,
                click_hits, creature_hits, frame_receipt.valid,
                frame_receipt.source_materials_required,
                frame_receipt.creature_material_plan_required,
                frame_receipt.creature_material_plan_command_count,
                frame_receipt.creature_material_plan_consumed,
                last_creature.valid, last_creature.map_x, last_creature.map_y,
                last_creature.creature_type, last_creature.depth,
                last_creature.asset_dst_rect.x,
                last_creature.asset_dst_rect.y,
                last_creature.asset_dst_rect.w,
                last_creature.asset_dst_rect.h);
        return 0;
    }

    push_dir = (fixture_dir + push_offset[requested_arrow] + 4) & 3;
    destination_x = target_x + dx[push_dir];
    destination_y = target_y + dy[push_dir];
    if (!dm2_v1_runtime_query_creature_at(11, destination_x,
                                          destination_y,
                                          &destination_before)) {
        fputs("push/pull destination pre-state unavailable\n", stderr);
        return 0;
    }
    if (verify_chain) {
        int source_complete = dm2_v1_runtime_tile_chain_mirrors_complete(
            11, target_x, target_y, creature_before, &source_contains);
        int destination_complete = dm2_v1_runtime_tile_chain_mirrors_complete(
            11, destination_x, destination_y, creature_before,
            &destination_contains);
        int membership_complete = dos_push_pull_two_cell_membership(
            dungeon, 11, target_x, target_y, destination_x, destination_y,
            chain_before, &chain_count_before);
        if (!source_complete || !source_contains || !destination_complete ||
            destination_contains || !membership_complete) {
            fprintf(stderr, "FAIL: push/pull pre-move chains source=%d/%d destination=%d/%d membership=%d/%d heads=%04x/%04x\n",
                    source_complete, source_contains, destination_complete,
                    destination_contains, membership_complete,
                    chain_count_before,
                    (uint16_t)dm2_v1_dungeon_get_first_thing(
                        dungeon, 11, target_x, target_y),
                    (uint16_t)dm2_v1_dungeon_get_first_thing(
                        dungeon, 11, destination_x, destination_y));
            return 0;
        }
        {
            /* Corrupt only this in-memory dungeon mirror, verify the live
             * guard rejects a real next-link mismatch, then restore it
             * before the retail input path runs. No archive bytes change. */
            uint8_t *raw_body = (uint8_t *)(uintptr_t)
                dm2_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)creature_before, NULL, NULL, NULL);
            uint8_t next_before[2];
            int corrupted_accepted;
            if (!raw_body) return 0;
            memcpy(next_before, raw_body, sizeof(next_before));
            raw_body[0] = 0u;
            raw_body[1] = 0u;
            corrupted_accepted = dm2_v1_runtime_tile_chain_mirrors_complete(
                11, target_x, target_y, creature_before, NULL);
            memcpy(raw_body, next_before, sizeof(next_before));
            if (corrupted_accepted ||
                !dm2_v1_runtime_tile_chain_mirrors_complete(
                    11, target_x, target_y, creature_before, NULL)) {
                fputs("FAIL: push/pull mirror guard admitted a nonterminal mismatch\n",
                      stderr);
                return 0;
            }
        }
    }
    /* Select one of the six source sectors over the rendered dungeon, then
     * click its retail GDAT arrow rectangle. */
    {
        DM2_V1_InterfaceRect arrow;
        int arrow_x, arrow_y;
        if (requested_arrow < 0 || requested_arrow >= 6) {
            fprintf(stderr, "invalid push/pull arrow %d\n", requested_arrow);
            return 0;
        }
        /* Pointer modes use the full 320x200 RECT_7 backbuffer and the
         * source's 20-pixel horizontal and 15-pixel vertical thresholds. */
        (void)M11_GameView_HandlePointerMove(
            view, scene.rect.x + pointer_x[requested_arrow],
            scene.rect.y + pointer_y[requested_arrow]);
        if (!dm2_v1_runtime_push_pull_has_selected_arrow()) {
            int unchanged = dm2_v1_runtime_push_pull_active();
            int16_t source_after = DM2_V1_RECORD_HANDLE_NULL;
            int16_t destination_after = DM2_V1_RECORD_HANDLE_NULL;
            if (!expect_blocked || !unchanged ||
                !dm2_v1_runtime_query_creature_at(
                    11, target_x, target_y, &source_after) ||
                !dm2_v1_runtime_query_creature_at(
                    11, destination_x, destination_y, &destination_after) ||
                source_after != creature_before ||
                destination_after != destination_before ||
                dm2_v1_runtime_get_party_x() != party_start_x ||
                dm2_v1_runtime_get_party_y() != party_start_y) {
                fprintf(stderr, "push/pull source arrow %d preview was not admitted (selected=%d)\n",
                        requested_arrow,
                        dm2_v1_runtime_push_pull_selected_arrow());
                dm2_v1_runtime_cancel_push_pull();
                return 0;
            }
            for (int h = 0; h < party_count; ++h) {
                DM2_V1_RuntimeSourceHeroStateReceipt after;
                if (!dm2_v1_runtime_get_source_hero_state((uint8_t)h,
                                                           &after) ||
                    after.cur_stamina != before[h].cur_stamina) {
                    fprintf(stderr, "blocked push/pull arrow %d changed hero %d stamina\n",
                            requested_arrow, h);
                    dm2_v1_runtime_cancel_push_pull();
                    return 0;
                }
            }
            dm2_v1_runtime_cancel_push_pull();
            printf("PASS: authentic SKSAVE0 DB4 M11 push/pull arrow %d is blocked by its destination with party and body unchanged\n",
                   requested_arrow);
            return 1;
        }
        if (expect_blocked ||
            dm2_v1_runtime_push_pull_selected_arrow() != requested_arrow) {
            fprintf(stderr, "push/pull source arrow %d preview was not admitted (selected=%d)\n",
                    requested_arrow,
                    dm2_v1_runtime_push_pull_selected_arrow());
            dm2_v1_runtime_cancel_push_pull();
            return 0;
        }
        {
            int selected_arrow = dm2_v1_runtime_push_pull_selected_arrow();
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, (uint16_t)(40 + selected_arrow), 29, 23,
                    &arrow) || arrow.w <= 0 || arrow.h <= 0) {
                fputs("push/pull selected source arrow rect unavailable\n", stderr);
                return 0;
            }
            arrow_x = arrow.x + arrow.w / 2;
            arrow_y = arrow.y + arrow.h / 2;
            fprintf(stderr, "push/pull arrow selected=%d rect=%d,%d %dx%d click=%d,%d active=%d\n",
                    selected_arrow, arrow.x, arrow.y, arrow.w, arrow.h,
                    arrow_x, arrow_y, dm2_v1_runtime_push_pull_active());
        }
        if (M11_GameView_HandlePointerButton(view, arrow_x, arrow_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) {
            fprintf(stderr, "push/pull source arrow click rejected at %d,%d active=%d\n",
                    arrow_x, arrow_y,
                    dm2_v1_runtime_push_pull_active());
            return 0;
        }
    }

    int16_t creature_after = DM2_V1_RECORD_HANDLE_NULL;
    int16_t creature_destination = DM2_V1_RECORD_HANDLE_NULL;
    if (!dm2_v1_runtime_query_creature_at(11, target_x, target_y,
                                          &creature_after) ||
        !dm2_v1_runtime_query_creature_at(11, destination_x, destination_y,
                                          &creature_destination)) {
        fputs("push/pull outcome cells unavailable\n", stderr);
        return 0;
    }
    if (failed_lift_fixture) {
        int unclamped_hero_count = 0;
        if (creature_after != creature_before ||
            creature_destination != destination_before ||
            dm2_v1_runtime_get_party_x() != party_start_x ||
            dm2_v1_runtime_get_party_y() != party_start_y ||
            dm2_v1_runtime_get_party_dir() != fixture_dir ||
            dm2_v1_runtime_push_pull_active()) {
            fputs("FAIL: failed lift changed party or body state\n", stderr);
            return 0;
        }
        for (int h = 0; h < party_count; ++h) {
            DM2_V1_RuntimeSourceHeroStateReceipt after;
            if (!dm2_v1_runtime_get_source_hero_state((uint8_t)h, &after))
                return 0;
            if (before[h].cur_hp > 0 &&
                before[h].cur_stamina > max_stamina[h] / 16) {
                if (before[h].cur_stamina > 5) ++unclamped_hero_count;
                int expected_stamina = before[h].cur_stamina > 5
                    ? before[h].cur_stamina - 5 : 0;
                if (after.cur_stamina != expected_stamina) {
                    fprintf(stderr, "FAIL: failed lift hero %d stamina %d -> %d\n",
                            h, before[h].cur_stamina, after.cur_stamina);
                    return 0;
                }
            } else if (after.cur_stamina != before[h].cur_stamina) {
                fprintf(stderr, "FAIL: failed lift changed gated hero %d stamina\n", h);
                return 0;
            }
        }
        if (unclamped_hero_count == 0) {
            fputs("FAIL: failed-lift fixture has no unclamped stamina witness\n", stderr);
            return 0;
        }
        puts("PASS: authentic SKSAVE0 failed lift keeps party and DB4 body in place and charges five stamina per eligible hero, clamped at zero");
        return 1;
    }
    if (stale_pose) {
        if (creature_after != creature_before ||
            creature_destination != destination_before ||
            dm2_v1_runtime_get_party_x() != party_start_x ||
            dm2_v1_runtime_get_party_y() != party_start_y) {
            fputs("FAIL: stale-pose fixture did not enter a pending transaction\n", stderr);
            return 0;
        }
        dm2_v1_runtime_set_position(11, party_start_x + 1,
                                    party_start_y, fixture_dir);
        for (int tick = 0; tick < 16; ++tick)
            dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_query_creature_at(11, target_x, target_y,
                                              &creature_after) ||
            !dm2_v1_runtime_query_creature_at(11, destination_x,
                                              destination_y,
                                              &creature_destination) ||
            creature_after != creature_before ||
            creature_destination != destination_before ||
            dm2_v1_runtime_get_party_x() != party_start_x + 1 ||
            dm2_v1_runtime_get_party_y() != party_start_y) {
            fputs("FAIL: stale party pose executed pending push/pull\n", stderr);
            return 0;
        }
        puts("PASS: authentic SKSAVE0 pending push/pull cancels after party pose changes");
        return 1;
    }
    int moved = creature_after == DM2_V1_RECORD_HANDLE_NULL &&
                creature_destination == creature_before;
    int waited_ticks = 0;
    /* A source walk delay can leave the admitted click pending. Advance
     * source ticks and require the body/party postcondition, rather than
     * accepting an unchanged body as a successful arrow-1 test. */
    for (int tick = 0; tick < (expect_move_blocked ? 16 : 64) && !moved; ++tick) {
        if (creature_after != creature_before ||
            creature_destination != destination_before ||
            dm2_v1_runtime_get_party_x() != party_start_x ||
            dm2_v1_runtime_get_party_y() != party_start_y) {
            fputs("FAIL: push/pull changed part of the pending transaction\n",
                  stderr);
            return 0;
        }
        dm2_v1_runtime_tick();
        ++waited_ticks;
        if (!dm2_v1_runtime_query_creature_at(11, target_x, target_y,
                                              &creature_after) ||
            !dm2_v1_runtime_query_creature_at(11, destination_x,
                                              destination_y,
                                              &creature_destination))
            return 0;
        moved = creature_after == DM2_V1_RECORD_HANDLE_NULL &&
                creature_destination == creature_before;
    }
    if (expect_move_blocked) {
        if (moved || creature_after != creature_before ||
            creature_destination != destination_before ||
            dm2_v1_runtime_get_party_x() != party_start_x ||
            dm2_v1_runtime_get_party_y() != party_start_y ||
            dm2_v1_runtime_get_party_dir() != fixture_dir) {
            fputs("FAIL: blocked pull moved the party or body\n", stderr);
            return 0;
        }
        for (int h = 0; h < party_count; ++h) {
            DM2_V1_RuntimeSourceHeroStateReceipt after;
            if (!dm2_v1_runtime_get_source_hero_state((uint8_t)h, &after))
                return 0;
            if (before[h].cur_hp > 0 &&
                before[h].cur_stamina > max_stamina[h] / 16) {
                if (after.cur_stamina >= before[h].cur_stamina ||
                    after.cur_stamina < 0) {
                    fprintf(stderr, "FAIL: blocked pull stamina hero %d: %d -> %d\n",
                            h, before[h].cur_stamina, after.cur_stamina);
                    return 0;
                }
            } else if (after.cur_stamina != before[h].cur_stamina) {
                fprintf(stderr, "FAIL: gated blocked pull changed hero %d stamina\n", h);
                return 0;
            }
        }
        printf("PASS: authentic SKSAVE0 pull arrow %d selected and charged stamina, but blocked party step kept party and DB4 body in place\n",
               requested_arrow);
        return 1;
    }
    int party_dx = dm2_v1_runtime_get_party_x() - party_start_x;
    int party_dy = dm2_v1_runtime_get_party_y() - party_start_y;
    int party_move_dir = (fixture_dir + command_for_arrow[requested_arrow] - 3) & 3;
    /* SKProject v5 skmove.cpp:197-347 and startend.cpp:900-907 reenter
     * PERFORM_MOVE on the terminal countdown tick. This fixed SKSAVE0
     * arrow-1 pose and in-memory hero state reach that tick after eight
     * runtime calls; the loop above also rejects any partial earlier move. */
    if (!pull_fixture && requested_arrow == 1 &&
        waited_ticks != (speed_aura_fixture ? 0 : 8)) {
        fprintf(stderr, "FAIL: push/pull arrow 1 moved after %d ticks, expected %d\n",
                waited_ticks, speed_aura_fixture ? 0 : 8);
        return 0;
    }
    if (!moved || party_dx != dx[party_move_dir] ||
        party_dy != dy[party_move_dir]) {
        fprintf(stderr, "FAIL: push/pull arrow %d did not move party and body (party=%d,%d source=%d destination=%d)\n",
                requested_arrow,
                dm2_v1_runtime_get_party_x(), dm2_v1_runtime_get_party_y(),
                creature_after, creature_destination);
        return 0;
    }
    if (verify_chain &&
        (!dm2_v1_runtime_tile_chain_mirrors_complete(
            11, target_x, target_y, creature_before, &source_contains) ||
         source_contains ||
         !dm2_v1_runtime_tile_chain_mirrors_complete(
             11, destination_x, destination_y, creature_before,
             &destination_contains) || !destination_contains ||
         !dos_push_pull_two_cell_membership(
             dungeon, 11, target_x, target_y, destination_x, destination_y,
             chain_after, &chain_count_after) ||
         chain_count_after != chain_count_before ||
         memcmp(chain_before, chain_after, sizeof(chain_before)) != 0)) {
        fputs("FAIL: push/pull changed or desynchronized the two tile chains\n",
              stderr);
        return 0;
    }
    if (verify_chain)
        printf("PASS: authentic SKSAVE0 push/pull two-cell handles are conserved and decoded/raw next links agree\n");
    for (int h = 0; h < party_count; ++h) {
        DM2_V1_RuntimeSourceHeroStateReceipt after;
        if (!dm2_v1_runtime_get_source_hero_state((uint8_t)h, &after)) {
            fprintf(stderr, "push/pull could not read hero %d after click\n", h);
            return 0;
        }
        if (before[h].cur_hp > 0 &&
            before[h].cur_stamina > max_stamina[h] / 16) {
            if (after.cur_stamina >= before[h].cur_stamina ||
                after.cur_stamina < 0) {
                fprintf(stderr, "FAIL: push/pull stamina hero %d did not decrease: %d -> %d\n",
                        h, before[h].cur_stamina, after.cur_stamina);
                fprintf(stderr, "      hp=%d max_stamina=%d threshold=%d party=%d,%d body=%d,%d outcome=%s event-leader=%d\n",
                        before[h].cur_hp, max_stamina[h], max_stamina[h] / 16,
                        dm2_v1_runtime_get_party_x(), dm2_v1_runtime_get_party_y(),
                        creature_after == DM2_V1_RECORD_HANDLE_NULL ? -1 : target_x,
                        creature_destination == DM2_V1_RECORD_HANDLE_NULL ? -1 : target_x - 1,
                        "moved", test_leader);
                return 0;
            }
        } else if (after.cur_stamina != before[h].cur_stamina) {
            fprintf(stderr, "FAIL: gated hero %d changed stamina during push/pull\n", h);
            return 0;
        }
    }
    printf("PASS: authentic SKSAVE0 DB4 M11 push/pull arrow %d runtime fixture lift/move at (%d,%d); party=%d,%d; body source=%d destination=%d; waited ticks=%d\n",
           requested_arrow, target_x, target_y,
           dm2_v1_runtime_get_party_x(), dm2_v1_runtime_get_party_y(),
           creature_after, creature_destination, waited_ticks);
    return 1;
}

static int dos_click_source_event(M11_GameViewState *view,
                                  const DM2_V1_DungeonInputOwner *owner,
                                  unsigned event, int spell_triangle)
{
    for (int y = 0; y < 200; ++y) {
        for (int x = 0; x < 320; ++x) {
            DM2_V1_DungeonInputReceipt route;
            int w2, w3;
            int routed = event >= 101u && event <= 108u
                ? dm2_v1_dungeon_input_owner_route_pc_spell(
                      owner, (int16_t)x, (int16_t)y,
                      DM1_V1_MOUSE_MASK_LEFT_PC34, &route)
                : dm2_v1_dungeon_input_owner_route_pc_view(
                      owner, DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT,
                      (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                      NULL, NULL, &route);
            if (!routed || route.event_index != event)
                continue;
            if (spell_triangle) {
                w2 = event > 96u ? y - route.source_y :
                    route.source_h + route.source_y - 1 - y;
                w3 = event != 96u && event != 97u ?
                    route.source_x + route.source_w - 1 - x : x - route.source_x;
                if (w3 <= w2) continue;
            }
            M11_GameInputResult result = M11_GameView_HandlePointerButton(
                view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
            return result == M11_GAME_INPUT_REDRAW;
        }
    }
    return 0;
}

static int dos_find_source_event_point(
    const DM2_V1_DungeonInputOwner *owner, unsigned event,
    int *out_x, int *out_y)
{
    if (!owner || !out_x || !out_y) return 0;
    for (int y = 0; y < 200; ++y) {
        for (int x = 0; x < 320; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (dm2_v1_dungeon_input_owner_route_pc_view(
                    owner, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) && route.accepted &&
                route.event_index == event) {
                *out_x = x;
                *out_y = y;
                return 1;
            }
        }
    }
    return 0;
}

typedef struct {
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_RecordPoolSet *pools;
    int edible_count;
    uint16_t map0_food_object;
    int map0_food_x;
    int map0_food_y;
    int map0_food_delta;
    uint16_t map0_water_object;
    uint16_t map0_water_charge;
    int map0_water_x;
    int map0_water_y;
} DM2_DosFoodSquareScan;

typedef struct {
    uint8_t champion;
    uint8_t slot;
    uint32_t object;
    DM2_V1_RuntimeInventoryIconSource source;
    DM2_V1_GdatWordQueryReceipt food;
} DM2_DosFoodInventoryCandidate;

static int dos_scan_food_square_thing(
    void *context, uint16_t thing, int type, int index,
    const uint8_t *record, int record_size, int level, int x, int y)
{
    DM2_DosFoodSquareScan *scan = (DM2_DosFoodSquareScan *)context;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_GdatWordQueryReceipt food;
    uint8_t cls1 = 0xffu, cls2 = 0xffu;
    uint16_t field = 0u;
    (void)index;
    if (!scan || !scan->loader || !scan->pools || !record || record_size < 4 ||
        type < 5 || type > 10 ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            thing, scan->pools, &cls1, &cls1_receipt) ||
        !dm2_v1_skproject_query_cls2_from_record(
            thing, scan->pools, &cls2, &cls2_receipt) ||
        !cls1_receipt.valid || !cls2_receipt.valid)
        return 0;
    if (level == 0 && !scan->map0_water_object &&
        dm2_v1_query_gdat_entry_data_index(
            scan->loader, cls1, cls2, DM2_GDAT_ENTRY_TYPE_WORD_VALUE,
            0, &field) && (field & 1u)) {
        uint16_t w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
        DM2_V1_SkprojectItemChargeReceipt charge;
        uint16_t amount = dm2_v1_skproject_add_item_charge(
            thing, &w2, 0, &charge);
        if (charge.valid && amount > 0) {
            scan->map0_water_object = thing;
            scan->map0_water_charge = amount;
            scan->map0_water_x = x;
            scan->map0_water_y = y;
        }
    }
    if (!dm2_v1_query_gdat_food_value_from_record_receipt(
            scan->loader, cls1, cls2, &food) || !food.accepted ||
        (int16_t)food.value == 0) return 0;
    ++scan->edible_count;
    if (level == 0 && !scan->map0_food_object) {
        scan->map0_food_object = thing;
        scan->map0_food_x = x;
        scan->map0_food_y = y;
        scan->map0_food_delta = (int16_t)food.value;
    }
    return 0;
}

/* Read-only check of admitted File_header square chains. The source may
 * attach items to walls; this census alone does not establish pickup. */
static int dos_scan_food_on_source_squares(
    DM2_V1_BootProfile *profile, DM2_DosFoodSquareScan *out_scan)
{
    const DM2_V1_DungeonData *dungeon = profile
        ? (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    DM2_DosFoodSquareScan scan;
    DM2_V1_RecordPoolSet pools;
    if (!dungeon || !dm2_v1_boot_asset_loader(profile) ||
        !dm2_v1_record_pool_set_init_from_dungeon(&pools, dungeon))
        return -1;
    memset(&scan, 0, sizeof(scan));
    scan.loader = dm2_v1_boot_asset_loader(profile);
    scan.pools = &pools;
    for (int level = 0; level < dungeon->level_count; ++level) {
        for (int y = 0; y < dungeon->level_heights[level]; ++y) {
            for (int x = 0; x < dungeon->level_widths[level]; ++x) {
                if (dm2_v1_dungeon_walk_square_things(
                        dungeon, level, x, y, 256,
                        dos_scan_food_square_thing, &scan) < 0) {
                    dm2_v1_record_pool_set_free(&pools);
                    return -1;
                }
            }
        }
    }
    dm2_v1_record_pool_set_free(&pools);
    printf("DM2 admitted static square scan: %d edible candidates across %d maps\n",
           scan.edible_count, dungeon->level_count);
    if (scan.map0_food_object)
        printf("DM2 map-0 edible square item: tile=(%d,%d) object=%04x food=%d\n",
               scan.map0_food_x, scan.map0_food_y,
               scan.map0_food_object, scan.map0_food_delta);
    if (out_scan) *out_scan = scan;
    return scan.edible_count;
}

typedef struct {
    uint16_t object;
    int matches;
} DM2_DosSquareOwnerCheck;

static int dos_count_square_owner(
    void *context, uint16_t thing, int type, int index,
    const uint8_t *record, int record_size, int level, int x, int y)
{
    DM2_DosSquareOwnerCheck *check = context;
    (void)type;
    (void)index;
    (void)record;
    (void)record_size;
    (void)level;
    (void)x;
    (void)y;
    if (check && thing == check->object) ++check->matches;
    return 0;
}

/* A real New Game DB10 food item is visible on map 16 from (4,4) facing
 * north. Use the viewport's published click target, then event 70. This
 * checks the complete pickup-to-mouth path at a test-selected source pose. */
static int dos_new_game_pickup_and_eat(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    uint8_t *framebuffer)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_GdatWordQueryReceipt food;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot;
    DM2_V1_DungeonInputOwner owner;
    DM2_DosSquareOwnerCheck square_owner;
    const uint16_t item = 0x2878u;
    uint8_t cls1 = 0xffu, cls2 = 0xffu;
    int saved_x, saved_y, saved_dir, hero, hand;
    int click_x = -1, click_y = -1, mouth_x = -1, mouth_y = -1;
    int expected_food, ok = 0;
    uint32_t sound_requests_before, equipped_before;

    if (!view || !profile || !framebuffer ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader ||
        dm2_v1_dungeon_get_tile_raw(dungeon, 16, 4, 3) != 48 ||
        !dm2_v1_dungeon_c_map_is_tile_passage(dungeon, 16, 4, 3) ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            item, pools, &cls1, &cls1_receipt) || !cls1_receipt.valid ||
        !dm2_v1_skproject_query_cls2_from_record(
            item, pools, &cls2, &cls2_receipt) || !cls2_receipt.valid ||
        !dm2_v1_query_gdat_food_value_from_record_receipt(
            loader, cls1, cls2, &food) || !food.accepted ||
        (int16_t)food.value != 250 ||
        !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) ||
        !dos_find_source_event_point(&owner, 70u, &mouth_x, &mouth_y))
        return 0;
    hero = dm2_v1_runtime_get_active_champion_index();
    hand = dm2_v1_runtime_get_active_hand();
    if (hero < 0 || hand < 0 || hand > 1 ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &before) ||
        before.cur_hp <= 0 ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu) return 0;
    saved_x = dm2_v1_runtime_get_party_x();
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(
        (uint8_t)hero, (uint8_t)hand);
    if (equipped_before == item) return 0;
    saved_y = dm2_v1_runtime_get_party_y();
    saved_dir = dm2_v1_runtime_get_party_dir();
    /* The previous passable adjacent pose at (4,4) sees direction-0 DB10
     * 0x2878 from the source-cell-3 side that cannot be clicked. Use its
     * passable tile for the authenticated same-square floor-pickup route. */
    dm2_v1_runtime_set_position(16, 4, 3, 0);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    for (int sy = 40; sy < 176 && click_x < 0; ++sy)
        for (int sx = 0; sx < 224; ++sx) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                hit.target_kind == 1 && hit.object_id == (int)item) {
                click_x = sx;
                click_y = sy;
                break;
            }
        }
    if (click_x < 0 || M11_GameView_HandlePointerButton(
            view, click_x, click_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != item ||
        dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)hero, (uint8_t)hand) != equipped_before ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != item ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[hero])
            ->inventory[hand] != equipped_before) goto done;
    memset(&square_owner, 0, sizeof(square_owner));
    square_owner.object = item;
    if (dm2_v1_dungeon_walk_square_things(
            dungeon, 16, 4, 3, 256, dos_count_square_owner,
            &square_owner) < 0 || square_owner.matches != 0) goto done;
    if (!view->inventoryPanelActive && M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW) goto done;
    expected_food = before.food + (int16_t)food.value;
    if (expected_food > 0x800) expected_food = 0x800;
    if (expected_food <= before.food) {
        fprintf(stderr, "DM2 natural-food fixture is capped: before=%d delta=%d\n",
                before.food, (int16_t)food.value);
        goto done;
    }
    sound_requests_before = dm2_v1_runtime_mouth_sound_request_count();
    if (M11_GameView_HandlePointerButton(
            view, mouth_x, mouth_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)hero, (uint8_t)hand) != equipped_before ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0xffffu ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[hero])
            ->inventory[hand] != equipped_before ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after) ||
        after.food != expected_food || after.water != before.water ||
        (after.heroflag & 0x3800u) != 0x3800u ||
        dm2_v1_runtime_mouth_sound_request_count() !=
            sound_requests_before + 1u) goto done;
    if (M11_GameView_HandleInput(view, M12_MENU_INPUT_BACK) !=
        M11_GAME_INPUT_REDRAW || view->inventoryPanelActive) goto done;
    printf("PASS: authentic DM2 DOS New Game food transfers from visible floor target to mouth (%d->%d)\n",
           before.food, after.food);
    ok = 1;
done:
    dm2_v1_runtime_set_position(0, saved_x, saved_y, saved_dir);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    return ok;
}

/* Move a charged original wall-square record into the in-memory hand.
 * This isolates event-70 effects; it does not establish visible pickup parity. */
static int dos_new_game_water_mouth_input(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    const DM2_DosFoodSquareScan *scan)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_RuntimeSourceHeroStateReceipt before = {0}, after = {0};
    DM2_V1_DungeonInputOwner owner;
    DM2_V1_SkprojectItemChargeReceipt charge;
    DM2_V1_SkprojectCutRecordReceipt cut;
    DM2_DosSquareOwnerCheck square_owner;
    DM2_V1_DungeonData *mutable_dungeon;
    DM2_V1_RecordPoolSet *mutable_pools;
    uint16_t w2;
    uint16_t raw_head;
    int16_t pool_head;
    const uint8_t *record = NULL;
    int hero, hand, x = -1, y = -1, expected_water;
    M11_GameInputResult result;
    uint32_t sound_requests_before;

    if (!view || !profile || !scan || !scan->map0_water_object ||
        scan->map0_water_charge < 2u ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools || !dungeon ||
        !(record = dm2_v1_record_pool_address(
            pools, (int16_t)scan->map0_water_object)) ||
        !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) ||
        !dos_find_source_event_point(&owner, 70u, &x, &y)) return 0;
    hero = dm2_v1_runtime_get_active_champion_index();
    hand = dm2_v1_runtime_get_active_hand();
    if (hero < 0 || (hand != 0 && hand != 1)) {
        for (int h = 0; h < dm2_v1_runtime_get_champion_count(); ++h) {
            if (dm2_v1_runtime_activate_action_hand(h, 0) ||
                dm2_v1_runtime_activate_action_hand(h, 1)) {
                hero = h;
                hand = dm2_v1_runtime_get_active_hand();
                break;
            }
        }
    }
    if (hero < 0 || hand < 0 || hand > 1 ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &before) ||
        before.cur_hp <= 0 ||
        (dm2_v1_runtime_get_leader_hand_object() != 0u &&
         dm2_v1_runtime_get_leader_hand_object() != 0xffffu)) {
        fprintf(stderr, "water hand setup: hero=%d hand=%d hp=%d\n",
                hero, hand, before.cur_hp);
        return 0;
    }
    mutable_dungeon = (DM2_V1_DungeonData *)(uintptr_t)dungeon;
    mutable_pools = (DM2_V1_RecordPoolSet *)(uintptr_t)pools;
    raw_head = (uint16_t)dm2_v1_dungeon_get_first_thing(
        dungeon, 0, scan->map0_water_x, scan->map0_water_y);
    pool_head = (int16_t)raw_head;
    memset(&cut, 0, sizeof(cut));
    if (!dm2_v1_record_pool_cut_from_list(
            mutable_pools, &pool_head, (int16_t)scan->map0_water_object) ||
        !dm2_v1_skproject_cut_record_from(
            mutable_dungeon, scan->map0_water_object, &raw_head,
            -1, -1, -1, &cut) || !cut.valid ||
        (uint16_t)pool_head != raw_head ||
        dm2_v1_dungeon_set_first_thing(
            mutable_dungeon, 0, scan->map0_water_x,
            scan->map0_water_y, raw_head) != 0) return 0;
    /* CUT_RECORD_FROM detaches the raw record. Match its pool link, then
     * verify the source wall square no longer owns the handle. */
    {
        uint8_t *held = dm2_v1_record_pool_address_mut(
            mutable_pools, (int16_t)scan->map0_water_object);
        if (!held) return 0;
        held[0] = 0xfeu;
        held[1] = 0xffu;
    }
    memset(&square_owner, 0, sizeof(square_owner));
    square_owner.object = scan->map0_water_object;
    if (dm2_v1_dungeon_walk_square_things(
            dungeon, 0, scan->map0_water_x, scan->map0_water_y, 256,
            dos_count_square_owner, &square_owner) < 0 ||
        square_owner.matches != 0 ||
        dm2_v1_runtime_set_leader_hand_object(
            scan->map0_water_object) != 0) return 0;
    w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
    if (dm2_v1_skproject_add_item_charge(
            scan->map0_water_object, &w2, 0, &charge) !=
        scan->map0_water_charge || !charge.valid) return 0;
    if (!view->inventoryPanelActive && M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
        M11_GAME_INPUT_REDRAW) return 0;
    sound_requests_before = dm2_v1_runtime_mouth_sound_request_count();
    result = M11_GameView_HandlePointerButton(
        view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    record = dm2_v1_record_pool_address(
        pools, (int16_t)scan->map0_water_object);
    if (!record || !dm2_v1_runtime_get_source_hero_state(
            (uint8_t)hero, &after)) return 0;
    w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
    expected_water = before.water + 0x320;
    if (expected_water > 0x800) expected_water = 0x800;
    if (result != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() !=
            scan->map0_water_object ||
        dm2_v1_skproject_add_item_charge(
            scan->map0_water_object, &w2, 0, &charge) + 1u !=
            scan->map0_water_charge || !charge.valid ||
        after.water != expected_water || after.food != before.food ||
        (after.heroflag & 0x3800u) != 0x3800u ||
        dm2_v1_runtime_mouth_sound_request_count() !=
            sound_requests_before + 1u) {
        fprintf(stderr, "water event: result=%d hand=%04x charge=%u before=%d after=%d expected=%d\n",
                result, (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                charge.new_charge, before.water, after.water, expected_water);
        return 0;
    }
    for (uint16_t remaining = scan->map0_water_charge - 2u;;
         --remaining) {
        result = M11_GameView_HandlePointerButton(
            view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        record = dm2_v1_record_pool_address(
            pools, (int16_t)scan->map0_water_object);
        if (!record) return 0;
        w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
        if (result != M11_GAME_INPUT_REDRAW ||
            dm2_v1_skproject_add_item_charge(
                scan->map0_water_object, &w2, 0, &charge) != remaining ||
            !charge.valid ||
            dm2_v1_runtime_get_leader_hand_object() !=
                scan->map0_water_object) return 0;
        if (remaining == 0u) break;
    }
    if (!dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &before) ||
        M11_GameView_HandlePointerButton(
            view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_IGNORED ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after) ||
        after.water != before.water ||
        dm2_v1_runtime_get_leader_hand_object() !=
            scan->map0_water_object) return 0;
    printf("PASS: authentic DM2 DOS water item %04x keeps hand, exhausts charges, raises water\n",
           scan->map0_water_object);
    return 1;
}

static int dos_count_edible_inventory_items(
    const DM2_V1_AssetLoader *loader, int *out_count,
    DM2_DosFoodInventoryCandidate *out_candidate)
{
    int count = 0;
    if (out_count) *out_count = 0;
    if (out_candidate) memset(out_candidate, 0, sizeof(*out_candidate));
    if (!loader || !out_count || !out_candidate) return 0;
    for (int champion = 0;
         champion < dm2_v1_runtime_get_champion_count(); ++champion) {
        DM2_V1_RuntimeSourceHeroStateReceipt hero_state;
        int has_action_hand =
            dm2_v1_runtime_is_item_hand_activable((uint8_t)champion, 0) ||
            dm2_v1_runtime_is_item_hand_activable((uint8_t)champion, 1);
        if (!dm2_v1_runtime_get_source_hero_state(
                (uint8_t)champion, &hero_state) || hero_state.cur_hp <= 0)
            continue;
        if (!has_action_hand) continue;
        for (int slot = 0; slot < 30; ++slot) {
            DM2_V1_RuntimeInventoryIconSource source;
            DM2_V1_GdatWordQueryReceipt food;
            uint32_t object = dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)champion, (uint8_t)slot);
            if (object == 0u || object == 0xffffu) continue;
            memset(&source, 0, sizeof(source));
            memset(&food, 0, sizeof(food));
            if (dm2_v1_runtime_get_inventory_icon_source(
                    (uint8_t)champion, (uint8_t)slot, &source) &&
                dm2_v1_query_gdat_food_value_from_record_receipt(
                    loader, source.category, source.item_type, &food) &&
                food.accepted && (int16_t)food.value != 0) {
                if (count == 0) {
                    out_candidate->champion = (uint8_t)champion;
                    out_candidate->slot = (uint8_t)slot;
                    out_candidate->object = object;
                    out_candidate->source = source;
                    out_candidate->food = food;
                }
                ++count;
            }
        }
    }
    *out_count = count;
    return 1;
}

/* Test the authentic inventory mouth event with source-owned food. If the
 * leader hand is empty or non-food, swap an authentic edible inventory record
 * into it while preserving one owner for every item. */
static int dos_resume_food_consume_input(
    M11_GameViewState *view, DM2_V1_BootProfile *profile)
{
    DM2_V1_DungeonInputOwner owner;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_RuntimeInventoryIconSource source;
    DM2_V1_GdatWordQueryReceipt food;
    DM2_DosFoodInventoryCandidate candidate;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    int hero = dm2_v1_runtime_get_active_champion_index();
    int hand = dm2_v1_runtime_get_active_hand();
    uint32_t original_hand = dm2_v1_runtime_get_leader_hand_object();
    int mouth_x = -1, mouth_y = -1;
    int inventory_opened = 0;
    int edible_inventory_count = -1;
    int candidate_was_swapped = 0;
    int leader_hand_is_food = 0;
    int dead_hand_food = 0;

    /* Casting leaves the source in curactmode 2. Selecting an action hand
     * returns to the physical-hand mode used by the mouth transaction. */
    if (view && profile && hero >= 0 && hand < 0) {
        if (!dm2_v1_runtime_activate_action_hand(hero, 0) &&
            !dm2_v1_runtime_activate_action_hand(hero, 1)) {
            fputs("DM2 food input admission failed: no action hand after spell mode\n",
                  stderr);
            return 0;
        }
        hand = dm2_v1_runtime_get_active_hand();
    }
    if (!view || !profile || hero < 0 || hand < 0 || hand > 1 ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &before) ||
        !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5)) {
        fprintf(stderr, "DM2 food input admission failed: hero=%d hand=%d profile=%p\n",
                hero, hand, (void *)profile);
        return 0;
    }
    if (!dos_count_edible_inventory_items(
            loader, &edible_inventory_count, &candidate)) {
        fprintf(stderr, "DM2 food input admission failed: inventory food scan has no loader (profile=%p loader=%p)\n",
                (void *)profile, (const void *)loader);
        return 0;
    }
    memset(&source, 0, sizeof(source));
    memset(&food, 0, sizeof(food));
    if (loader && original_hand != 0u && original_hand != 0xffffu) {
        const DM2_V1_DungeonData *dungeon =
            (const DM2_V1_DungeonData *)profile->dungeon_data;
        DM2_V1_RecordPoolSet hand_pools;
        DM2_V1_SkprojectQueryCls1Receipt hand_cls1_receipt;
        DM2_V1_SkprojectQueryCls2Receipt hand_cls2_receipt;
        uint8_t hand_cls1 = 0xffu, hand_cls2 = 0xffu;
        if (dungeon && dm2_v1_record_pool_set_init_from_dungeon(
                &hand_pools, dungeon)) {
            leader_hand_is_food =
                dm2_v1_skproject_query_cls1_from_record_ex(
                    (uint16_t)original_hand, &hand_pools, &hand_cls1,
                    &hand_cls1_receipt) && hand_cls1_receipt.valid &&
                dm2_v1_skproject_query_cls2_from_record(
                    (uint16_t)original_hand, &hand_pools, &hand_cls2,
                    &hand_cls2_receipt) && hand_cls2_receipt.valid &&
                dm2_v1_query_gdat_food_value_from_record_receipt(
                    loader, hand_cls1, hand_cls2, &food) &&
                food.accepted && (int16_t)food.value != 0;
            if (leader_hand_is_food) {
                (void)dm2_v1_runtime_get_inventory_icon_source(
                    (uint8_t)hero, (uint8_t)hand, &source);
                source.source_record = (uint16_t)original_hand;
                source.category = hand_cls1;
                source.item_type = hand_cls2;
            }
            dm2_v1_record_pool_set_free(&hand_pools);
        }
    }
    if (leader_hand_is_food && before.cur_hp <= 0)
        dead_hand_food = 1;
    if (leader_hand_is_food) {
        candidate.champion = (uint8_t)hero;
        candidate.slot = (uint8_t)hand;
        candidate.object = original_hand;
        candidate.source = source;
        candidate.food = food;
    } else {
        if (edible_inventory_count == 0) {
            puts("SKIP: no living DM2 DOS hero has edible GDAT food and an activable action hand");
            return 1;
        }
        /* Food can only be consumed by the active champion. Select one of
         * that champion's real action hands; spell mode is not hand focus. */
        if (hero != candidate.champion) {
            if (!dm2_v1_runtime_activate_action_hand(candidate.champion, 0) &&
                !dm2_v1_runtime_activate_action_hand(candidate.champion, 1)) {
                fputs("DM2 food input admission failed: food owner has no activable action hand\n",
                      stderr);
                return 0;
            }
            hero = candidate.champion;
            hand = dm2_v1_runtime_get_active_hand();
            original_hand = dm2_v1_runtime_get_leader_hand_object();
            if (hand < 0 || hand > 1 ||
                !dm2_v1_runtime_get_source_hero_state(
                    (uint8_t)hero, &before)) return 0;
        }
        source = candidate.source;
        food = candidate.food;
    }
    /* A capped food meter cannot prove consumption: the authentic source
     * event may consume the item while leaving the visible value unchanged.
     * Keep this fixture observational and report that case as a skip. */
    if (!dead_hand_food && before.cur_hp > 0) {
        int expected_food = before.food + (int16_t)food.value;
        if (expected_food > 0x800) expected_food = 0x800;
        if (expected_food <= before.food) {
            puts("SKIP: DM2 DOS food meter is capped; consumption is not measurable");
            return 1;
        }
    }
    if (!view->inventoryPanelActive) {
        if (M11_GameView_HandleInput(
                view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW) {
            fputs("DM2 food input admission failed: inventory panel did not open\n",
                  stderr);
            return 0;
        }
        inventory_opened = 1;
    }
    if (!dos_find_source_event_point(&owner, 70u, &mouth_x, &mouth_y)) {
        if (inventory_opened)
            (void)M11_GameView_HandleInput(
                view, M12_MENU_INPUT_INVENTORY_TOGGLE);
        fputs("DM2 food input admission failed: no source event 70 hitbox\n",
              stderr);
        return 0;
    }

    if (dead_hand_food) {
        M11_GameInputResult input_result = M11_GameView_HandlePointerButton(
            view, mouth_x, mouth_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (input_result == M11_GAME_INPUT_IGNORED &&
            dm2_v1_runtime_get_leader_hand_object() == original_hand &&
            dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after) &&
            after.food == before.food) {
            if (inventory_opened && M11_GameView_HandleInput(view,
                    M12_MENU_INPUT_INVENTORY_TOGGLE) != M11_GAME_INPUT_REDRAW)
                return 0;
            puts("PASS: authentic DM2 DOS mouth event rejects food held by a dead leader");
            return 1;
        }
        fputs("FAIL: dead DM2 leader changed state when consuming held food\n",
              stderr);
        return 0;
    }

    /* Pick up the authentic inventory food through CLICK_ITEM_SLOT so the
     * cursor owns it and the source slot is empty before the mouth event. */
    if (original_hand != candidate.object) {
        DM2_V1_ClickItemSlotReceipt click;
        if (original_hand != 0u && original_hand != 0xffffu) {
            const uint32_t equipped =
                dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)hero, (uint8_t)hand);
            if (dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0 ||
                dm2_v1_runtime_set_champion_inventory_object(
                    (uint8_t)hero, (uint8_t)hand, equipped) != 0) return 0;
            original_hand = 0xffffu;
        }
        memset(&click, 0, sizeof(click));
        if ((original_hand != 0u && original_hand != 0xffffu) ||
            hero != candidate.champion ||
            !dm2_v1_runtime_click_item_slot(
                (int16_t)(8 + candidate.slot), &click) ||
            dm2_v1_runtime_get_leader_hand_object() != candidate.object ||
            dm2_v1_runtime_get_champion_inventory_object(
                candidate.champion, candidate.slot) != 0u) {
            fprintf(stderr, "DM2 food pickup: original=%04x candidate=%04x hero=%d owner=%u slot=%u held=%04x slotnow=%04x handled=%d swapped=%d\n",
                    (unsigned)original_hand, (unsigned)candidate.object,
                    hero, candidate.champion, candidate.slot,
                    (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                    (unsigned)dm2_v1_runtime_get_champion_inventory_object(
                        candidate.champion, candidate.slot),
                    click.handled, click.item_swapped);
            return 0;
        }
        candidate_was_swapped = 1;
    }

    {
        int expected_food = before.food + (int16_t)food.value;
        M11_GameInputResult input_result;
        const uint32_t candidate_hand = dm2_v1_runtime_get_leader_hand_object();
        const uint32_t active_slot_before =
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)hero, (uint8_t)hand);
        const uint32_t candidate_slot_before =
            dm2_v1_runtime_get_champion_inventory_object(
                candidate.champion, candidate.slot);
        int have_after;
        if (expected_food > 0x800) expected_food = 0x800;
        input_result = M11_GameView_HandlePointerButton(
            view, mouth_x, mouth_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        have_after = dm2_v1_runtime_get_source_hero_state(
            (uint8_t)hero, &after);
        if (input_result == M11_GAME_INPUT_REDRAW &&
            dm2_v1_runtime_get_leader_hand_object() == 0xffffu &&
            /* The mouth consumes the cursor object; an unrelated action
             * hand slot remains owned by the hero (dm2byf.cpp:7240). */
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)hero, (uint8_t)hand) == active_slot_before &&
            (!candidate_was_swapped ||
             dm2_v1_runtime_get_champion_inventory_object(
                 candidate.champion, candidate.slot) ==
                    0u) &&
            have_after && after.food > before.food &&
            after.food == expected_food) {
            if (inventory_opened && M11_GameView_HandleInput(view,
                    M12_MENU_INPUT_INVENTORY_TOGGLE) != M11_GAME_INPUT_REDRAW)
                return 0;
            puts("PASS: authentic DM2 DOS mouth event consumes the leader's GDAT food item");
            return 1;
        }
        fprintf(stderr, "DM2 mouth verification: input=%d candidate=%04x leaderHandBefore=%04x leaderHandAfter=%04x activeSlotBefore=%04x activeSlotAfter=%04x sourceSlotBefore=%04x sourceSlotAfter=%04x food=%d expected=%d delta=%d\n",
                input_result, candidate.object, (unsigned)candidate_hand,
                (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                (unsigned)active_slot_before,
                (unsigned)dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)hero, (uint8_t)hand),
                (unsigned)candidate_slot_before,
                (unsigned)dm2_v1_runtime_get_champion_inventory_object(
                    candidate.champion, candidate.slot),
                have_after ? after.food : -1, expected_food,
                (int16_t)food.value);
    }
    if (inventory_opened)
        (void)M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE);
    fputs("FAIL: active leader-hand food did not complete the source mouth transaction\n",
          stderr);
    return 0;
}

static int dos_new_game_spell_input(
    M11_GameViewState *view, const DM2_V1_DungeonInputOwner *owner)
{
    for (int i = 0; i < dm2_v1_runtime_get_champion_count(); ++i) {
        DM2_V1_RuntimeSourceHeroStateReceipt initial = {0}, entered = {0};
        DM2_V1_RuntimeSourceHeroStateReceipt rejected = {0}, recanted = {0};
        unsigned triangle;
        if (!dm2_v1_runtime_get_source_hero_state((uint8_t)i, &initial) ||
            initial.cur_hp <= 0 || initial.cur_mp < 1 ||
            initial.rune_count != 0 || initial.hand_cooldown[2] != 0)
            continue;
        triangle = 95u + (unsigned)((initial.party_position -
                                      view->dm2State.party_dir) & 3);
        if (!dos_click_source_event(view, owner, triangle, 1) ||
            !view->spellPanelOpen) {
            fprintf(stderr, "FAIL: DOS spell triangle event %u did not open the panel for hero %d (party=%u facing=%u)\n",
                    triangle, i, initial.party_position,
                    view->dm2State.party_dir);
            return 0;
        }
        {
            static uint8_t spell_frame[M11_FB_WIDTH * M11_FB_HEIGHT];
            DM2_V1_HudPartyState party;
            M11_GameView_Draw(view, spell_frame,
                              M11_FB_WIDTH, M11_FB_HEIGHT);
            if (!dm2_v1_runtime_last_hud_party_state(&party) ||
                party.dos_spell_selected_hero_index != i ||
                !dos_squad_icons_match_source(
                    (DM2_V1_BootProfile *)view->dm2BootProfile,
                    spell_frame)) {
                fputs("FAIL: DOS selected-spell squad icon differs from GDAT\n",
                      stderr);
                return 0;
            }
        }
        if (!dos_click_source_event(view, owner, 101u, 0) ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)i, &entered)) {
            fprintf(stderr, "FAIL: DOS spell rune event 101 did not reach hero %d\n", i);
            return 0;
        }
        if (entered.rune_count != 1 || entered.cur_mp >= initial.cur_mp) {
            fprintf(stderr, "FAIL: DOS rune entry state hero %d: rune_count=%u MP %d -> %d\n",
                    i, entered.rune_count, initial.cur_mp, entered.cur_mp);
            return 0;
        }
        if (!dos_click_source_event(view, owner, 107u, 0) ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)i, &recanted) ||
            recanted.rune_count != 0 || recanted.cur_mp != entered.cur_mp) {
            fprintf(stderr, "FAIL: DOS spell recant event 107 did not preserve entered state for hero %d\n", i);
            return 0;
        }
        if (recanted.cur_mp > 0) {
            if (!dos_click_source_event(view, owner, 101u, 0) ||
                !dos_click_source_event(view, owner, 108u, 0) ||
                !dm2_v1_runtime_get_source_hero_state((uint8_t)i, &rejected) ||
                rejected.rune_count != 0 || rejected.cur_mp >= recanted.cur_mp ||
                view->spellPanelOpen ||
                strcmp(view->inspectTitle, "DM2 SPELL REJECTED") != 0 ||
                !strstr(view->inspectDetail, "0X20")) {
                fprintf(stderr, "FAIL: DOS invalid spell click did not consume the source rune (hero=%d count=%u MP=%d/%d panel=%d title=%s detail=%s)\n",
                        i, rejected.rune_count, rejected.cur_mp, recanted.cur_mp,
                        view->spellPanelOpen, view->inspectTitle,
                        view->inspectDetail);
                return 0;
            }
        }
        puts("PASS: new-game DOS spell mode enters/recants and casts with the source no-hand sentinel");
        return 1;
    }
    puts("SKIP: new-game DOS has no eligible champion for spell input");
    return 1;
}

static int dos_status_pane_runtime_geometry_check(
    DM2_V1_BootProfile *profile)
{
    DM2_V1_BootExpandedRectReceipt rect;
    const int trace_count = dm2_v1_runtime_last_hud_material_trace_count();
    if (!profile || trace_count <= 0 ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 0xa1u, &rect) ||
        !rect.valid || !rect.raw4_hash) return 0;
    for (int i = 0; i < trace_count; ++i) {
        DM2_V1_RuntimeHudMaterialTrace trace;
        if (!dm2_v1_runtime_last_hud_material_trace(i, &trace) ||
            trace.kind != DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE ||
            trace.destination_rect_id != 0xa1u) continue;
        if (!trace.consumed || trace.gdat_category !=
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL || trace.gdat_index != 2 ||
            trace.destination_table_hash != rect.raw4_hash ||
            trace.destination.x != rect.rect.x ||
            trace.destination.y != rect.rect.y ||
            trace.destination.w != rect.rect.w ||
            trace.destination.h != rect.rect.h ||
            trace.width != rect.rect.w || trace.height != rect.rect.h) return 0;
        printf("PASS: authentic DOS runtime status pane uses full RAW4 rect %d,%d %dx%d\n",
               rect.rect.x, rect.rect.y, rect.rect.w, rect.rect.h);
        return 1;
    }
    fprintf(stderr, "DM2 DOS runtime did not consume status pane trace (count=%d)\n",
            trace_count);
    return 0;
}

static int dos_inventory_icons_match_retail_gdat(
    DM2_V1_BootProfile *profile,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT],
    int require_icons)
{
    static const uint16_t inventory_slot_rects[30] = {
        0x01fbu, 0x01fcu, 0x01fdu, 0x01feu, 0x01ffu, 0x0200u,
        0x0201u, 0x0202u, 0x0203u, 0x0204u, 0x0205u, 0x0206u,
        0x0207u, 0x0208u, 0x0209u, 0x020au, 0x020bu, 0x020cu,
        0x020du, 0x020eu, 0x020fu, 0x0210u, 0x0211u, 0x0212u,
        0x0213u, 0x0214u, 0x0215u, 0x0216u, 0x0217u, 0x0218u
    };
    const DM2_V1_AssetLoader *loader =
        profile ? dm2_v1_boot_asset_loader(profile) : NULL;
    int champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    unsigned int icons_checked = 0u;
    unsigned int background_texels_checked = 0u;
    DM2_V1_InterfaceRect viewport;

    if (!loader || champion < 0 || champion >= 4 ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport)) return 0;
    {
        DM2_V1_QueryGdatSummaryImageReceipt background_summary;
        DM2_V1_GdatGfxRawMaterialReceipt background_material;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *background = NULL;
        int width = 0;
        int height = 0;
        memset(&background_summary, 0, sizeof(background_summary));
        memset(&background_material, 0, sizeof(background_material));
        if (dm2_v1_query_gdat_summary_image_receipt(
                loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0,
                &background_summary) && background_summary.accepted &&
            background_summary.colors == 16u &&
            dm2_v1_gdat_image_raw_material_receipt(
                loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0,
                &background_material) && background_material.accepted &&
            background_material.receipt_hash) {
            background = dm2_v1_asset_load_image_field(
                loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0,
                &width, &height, &format);
        }
        if (background && width > 0 && height > 0 &&
            (format == DM2_IMG_FMT_IMG3 || format == DM2_IMG_FMT_U4)) {
            for (int slot = 14; slot < 30; ++slot) {
                DM2_V1_BootExpandedRectReceipt rect;
                int x, y;
                uint8_t index;
                memset(&rect, 0, sizeof(rect));
                if (!dm2_v1_boot_query_expanded_rect_receipt(
                        profile, inventory_slot_rects[slot], &rect) ||
                    !rect.valid || rect.rect.w < 3 || rect.rect.h < 3 ||
                    rect.rect.x < 0 || rect.rect.y < 0 ||
                    rect.rect.x + rect.rect.w > width ||
                    rect.rect.y + rect.rect.h > height ||
                    viewport.x + rect.rect.x + rect.rect.w > M11_FB_WIDTH ||
                    viewport.y + rect.rect.y + rect.rect.h > M11_FB_HEIGHT) continue;
                /* Late inventory cells have no selection slab. The fixed
                 * lower-right texel is outside the centered item glyph in
                 * the resumed retail save and remains owned by CHARSHEET. */
                x = rect.rect.x + rect.rect.w - 2;
                y = rect.rect.y + rect.rect.h - 2;
                index = background[(size_t)y * (size_t)width + (size_t)x];
                if (index < 16u &&
                    framebuffer[(size_t)(viewport.y + y) * M11_FB_WIDTH +
                                (size_t)(viewport.x + x)] ==
                        background_summary.palette16[index]) {
                    ++background_texels_checked;
                }
            }
        }
        dm2_v1_asset_free_pixels(background);
    }
    for (int slot = 0; slot < 30; ++slot) {
        DM2_V1_RuntimeInventoryIconSource source;
        DM2_V1_QueryGdatSummaryImageReceipt summary;
        DM2_V1_GdatGfxRawMaterialReceipt material;
        DM2_V1_InterfaceRect destination;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *pixels = NULL;
        int width = 0;
        int height = 0;
        int16_t source_x = 0;
        int16_t source_y = 0;
        int matches = 1;

        memset(&source, 0, sizeof(source));
        memset(&summary, 0, sizeof(summary));
        memset(&material, 0, sizeof(material));
        memset(&destination, 0, sizeof(destination));
        if (!dm2_v1_runtime_get_inventory_icon_source(
                (uint8_t)champion, (uint8_t)slot, &source)) continue;
        {
            int summary_ok = dm2_v1_query_gdat_summary_image_receipt(
                loader, source.category, source.item_type,
                source.image_field, &summary);
            int material_ok = dm2_v1_gdat_image_raw_material_receipt(
                loader, source.category, source.item_type,
                source.image_field, &material);
            if (!summary_ok || !summary.accepted || summary.colors != 16u ||
                !material_ok || !material.accepted || !material.receipt_hash)
                continue;
            pixels = dm2_v1_asset_load_image_field(
                loader, source.category, source.item_type,
                source.image_field, &width, &height, &format);
            if (!pixels || width <= 0 || height <= 0 ||
                (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4)) {
                dm2_v1_asset_free_pixels(pixels);
                continue;
            }
            if (!dm2_v1_boot_query_blit_rect_details(
                    profile, inventory_slot_rects[slot], width, height, &destination,
                    &source_x, &source_y) ||
                source_x < 0 || source_y < 0 || destination.x < 0 ||
                destination.y < 0 || destination.w <= 0 || destination.h <= 0 ||
                source_x + destination.w > width ||
                source_y + destination.h > height ||
                viewport.x + destination.x + destination.w > M11_FB_WIDTH ||
                viewport.y + destination.y + destination.h > M11_FB_HEIGHT) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
            }
        }
        for (int row = 0; matches && row < destination.h; ++row) {
            for (int column = 0; column < destination.w; ++column) {
                const uint8_t index = pixels[
                    (size_t)(source_y + row) * (size_t)width +
                    (size_t)(source_x + column)];
                const size_t offset =
                    (size_t)(viewport.y + destination.y + row) * M11_FB_WIDTH +
                    (size_t)(viewport.x + destination.x + column);
                if (index >= 16u) {
                    fprintf(stderr, "DM2 inventory icon index invalid at slot %d (%u)\n",
                            slot, (unsigned)index);
                    matches = 0;
                    break;
                }
                if (index != 0x0cu &&
                    framebuffer[offset] != summary.palette16[index]) {
                    fprintf(stderr,
                            "DM2 inventory icon pixel differs at slot %d source=%u,%u index=%u got=%u expected=%u\n",
                            slot, row, column, index,
                            framebuffer[offset], summary.palette16[index]);
                    matches = 0;
                    break;
                }
            }
        }
        dm2_v1_asset_free_pixels(pixels);
        if (!matches) return 0;
        ++icons_checked;
    }
    if (icons_checked == 0u && require_icons) {
        fputs("DM2 inventory panel has no source-mapped items in hero slots 0..29\n",
              stderr);
        return 0;
    }
    if (icons_checked > 0u)
        printf("PASS: DM2 DOS inventory displays %u source-mapped GDAT icons at retail slot rectangles\n",
               icons_checked);
    else
        puts("PASS: empty new-game inventory has no item icons to compare");
    if (background_texels_checked < 4u) {
        fprintf(stderr,
                "DM2 DOS inventory verified only %u retail CHARSHEET background texels in late slots\n",
                background_texels_checked);
        fputs("DM2 DOS inventory source background comparison is incomplete\n",
              stderr);
        return 0;
    }
    printf("PASS: DM2 DOS late inventory slots retain %u retail CHARSHEET background texels\n",
           background_texels_checked);
    return 1;
}

static unsigned int dos_other_hand_transactions;
static unsigned int dos_light_item_transactions;
static unsigned int dos_light_item_candidates;
static int dos_inventory_other_hand_clicks(
    M11_GameViewState *view, DM2_V1_BootProfile *profile);
static int dos_inventory_source_rect_unique_point(
    DM2_V1_BootProfile *profile, int source_slot, int *out_x, int *out_y);

static int dos_inventory_item_requests_light_recalc(
    DM2_V1_BootProfile *profile, uint8_t champion, uint8_t slot)
{
    const DM2_V1_AssetLoader *loader =
        profile ? dm2_v1_boot_asset_loader(profile) : NULL;
    DM2_V1_RuntimeInventoryIconSource source;
    uint16_t dbspec0 = 0u;
    memset(&source, 0, sizeof(source));
    return loader && dm2_v1_runtime_get_inventory_icon_source(
               champion, slot, &source) &&
           dm2_v1_query_gdat_entry_data_index(
               loader, source.category, source.item_type, 11, 0, &dbspec0) &&
           (dbspec0 & 0x0010u) != 0u;
}

static int dos_inventory_item_survey_check(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    const DM2_V1_AssetLoader *loader, uint8_t *framebuffer,
    uint32_t expected_item);

static int dos_light_inventory_item_click_roundtrip(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    uint8_t champion, uint8_t slot)
{
    uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
    DM2_V1_CLightM11Receipt light_before, light_after;
    const uint32_t item = dm2_v1_runtime_get_champion_inventory_object(
        champion, slot);
    const uint32_t held_before = dm2_v1_runtime_get_leader_hand_object();
    const int source_slot = 8 + slot;
    int x, y;
    int light_before_valid;
    M11_GameInputResult result;

    if (!view || !profile || !view->inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != champion ||
        item == 0u || item == 0xffffu ||
        !dos_inventory_item_requests_light_recalc(profile, champion, slot) ||
        !dos_inventory_source_rect_unique_point(
            profile, source_slot, &x, &y)) {
        fprintf(stderr,
                "Light click setup failed: panel=%d eye=%d champion=%u slot=%u item=%04x\n",
                view ? view->inventoryPanelActive : 0,
                dm2_v1_runtime_get_inventory_eye_champion_index(),
                (unsigned)champion, (unsigned)slot, (unsigned)item);
        return 0;
    }
    memset(&light_before, 0, sizeof(light_before));
    memset(&light_after, 0, sizeof(light_after));
    light_before_valid = dm2_v1_runtime_current_c_light_receipt(&light_before) &&
                         light_before.valid;
    if (held_before != 0u && held_before != 0xffffu &&
        dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0) {
        DM2_V1_SessionState snapshot;
        fprintf(stderr,
                "Light click could not clear cursor: hand=%04x snapshot=%d\n",
                (unsigned)held_before,
                dm2_v1_runtime_get_session_snapshot(&snapshot));
        return 0;
    }

    result = M11_GameView_HandlePointerButton(
        view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    {
        uint32_t slot_after = dm2_v1_runtime_get_champion_inventory_object(
            champion, slot);
        if (result != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != item ||
            (slot_after != 0u && slot_after != 0xffffu)) {
            fprintf(stderr,
                    "Light first click failed: rect=%x xy=%d,%d result=%d hand=%04x slot=%04x\n",
                    (unsigned)(0x01fbu + slot), x, y, (int)result,
                    (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                    (unsigned)slot_after);
            goto restore;
        }
    }
    if (light_before_valid && light_before.dynamic_map) {
        if (!dm2_v1_runtime_current_c_light_receipt(&light_after) ||
            !light_after.valid || !light_after.dynamic_map) {
            fprintf(stderr,
                    "Light first click left invalid C_LIGHT receipt (before=%d/%d after=%d/%d)\n",
                    light_before.valid, light_before.dynamic_map,
                    light_after.valid, light_after.dynamic_map);
            goto restore;
        }
    }

    result = M11_GameView_HandlePointerButton(
        view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (result != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        dm2_v1_runtime_get_champion_inventory_object(champion, slot) != item) {
        fprintf(stderr,
                "Light source re-equip policy: result=%d hand=%04x slot=%04x\n",
                (int)result,
                (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                (unsigned)dm2_v1_runtime_get_champion_inventory_object(
                    champion, slot));
        goto restore;
    }

    /* With the corrected DOS hero mask, this saved light item fits its
     * equipment cell again. Restore only the test's previous cursor owner. */
    if (dm2_v1_runtime_set_champion_inventory_object(
            champion, slot, item) != 0 ||
        dm2_v1_runtime_set_leader_hand_object(held_before) != 0) {
        fputs("Light test fixture owner restore setter failed\n", stderr);
        return 0;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (dm2_v1_runtime_get_champion_inventory_object(champion, slot) != item ||
        dm2_v1_runtime_get_leader_hand_object() != held_before ||
        (light_before_valid && light_before.dynamic_map &&
         (!dm2_v1_runtime_current_c_light_receipt(&light_after) ||
          !light_after.valid || !light_after.dynamic_map ||
          light_after.source_state_hash != light_before.source_state_hash))) {
        fprintf(stderr,
                "Light fixture restore mismatch: item=%04x/%04x hand=%04x/%04x C_LIGHT=%d/%d hash=%08x/%08x\n",
                (unsigned)dm2_v1_runtime_get_champion_inventory_object(
                    champion, slot), (unsigned)item,
                (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                (unsigned)held_before, light_after.valid,
                light_after.dynamic_map, light_after.source_state_hash,
                light_before.source_state_hash);
        return 0;
    }
    ++dos_light_item_transactions;
    if (light_before_valid && light_before.dynamic_map)
        printf("PASS: authentic DM2 DOS DBSPEC 0x10 item hero %u slot %u recalculates light and re-equips; test cursor restored\n",
               (unsigned)champion, (unsigned)slot);
    else
        printf("PASS: authentic DM2 DOS DBSPEC 0x10 item hero %u slot %u transfers despite dirty-light receipt; map has no dynamic C_LIGHT receipt\n",
               (unsigned)champion, (unsigned)slot);
    return 1;

restore:
    if (held_before != 0u && held_before != 0xffffu)
        (void)dm2_v1_runtime_set_leader_hand_object(held_before);
    return 0;
}

static int dos_select_inventory_eye_through_portrait(
    M11_GameViewState *view, DM2_V1_BootProfile *profile, int champion)
{
    DM2_V1_DungeonInputOwner owner;
    if (!view || !profile || champion < 0 || champion >= 4) return 0;
    if (view->inventoryPanelActive && M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW) return 0;
    if (dm2_v1_runtime_get_inventory_eye_champion_index() != champion &&
        (!dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) ||
         !dos_click_source_event(view, &owner, 7u + (unsigned)champion, 0) ||
         dm2_v1_runtime_get_inventory_eye_champion_index() != champion))
        return 0;
    return 1;
}

static int dos_inventory_source_rect_unique_point(
    DM2_V1_BootProfile *profile, int source_slot, int *out_x, int *out_y)
{
    DM2_V1_DungeonInputOwner owner;
    if (!profile || source_slot < 0 || source_slot >= 38 || !out_x || !out_y)
        return 0;
    if (source_slot < 8) {
        DM2_V1_GdatRaw4BlitPlacement eye_placement;
        DM2_V1_QueryGdatSummaryImageReceipt eye_image;
        DM2_V1_InterfaceRect viewport;
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
        memset(&eye_placement, 0, sizeof(eye_placement));
        memset(&eye_image, 0, sizeof(eye_image));
        const int eye_visible = loader &&
            dm2_v1_boot_query_blit_rect_for_dimensions(profile, 5u, 224, 136,
                                                       &viewport) &&
            dm2_v1_query_gdat_summary_image_receipt(loader,
                DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x20, &eye_image) &&
            eye_image.accepted &&
            dm2_v1_gdat_door_overlay_query_raw4_blit_placement(loader,
                0x222, eye_image.metadata.width, eye_image.metadata.height,
                &eye_placement);
        for (unsigned ordinal = 0;
             ordinal < DM2_TOUCHCLICK_Compat_GetViewZoneCount(
                 DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT); ++ordinal) {
            Dm2TouchClickZonePc34Compat zone;
            if (!DM2_TOUCHCLICK_Compat_GetViewZone(
                    DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    ordinal, &zone) ||
                zone.commandId != (unsigned)(20 + source_slot) ||
                !(zone.buttonMask & DM1_V1_MOUSE_MASK_LEFT_PC34) ||
                zone.w <= 0 || zone.h <= 0) continue;
            for (int y = zone.y; y < zone.y + zone.h; ++y) {
                for (int x = zone.x; x < zone.x + zone.w; ++x) {
                    if (eye_visible &&
                        x - viewport.x >= eye_placement.destination.x &&
                        x - viewport.x < eye_placement.destination.x + eye_placement.destination.w &&
                        y - viewport.y >= eye_placement.destination.y &&
                        y - viewport.y < eye_placement.destination.y + eye_placement.destination.h)
                        continue;
                    *out_x = x;
                    *out_y = y;
                    return 1;
                }
            }
        }
        return 0;
    }
    if (!dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5))
        return 0;
    for (int y = 0; y < 200; ++y) {
        for (int x = 0; x < 320; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (dm2_v1_dungeon_input_owner_route_pc_view(
                    &owner, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) && route.accepted &&
                route.event_index == (unsigned)(20 + source_slot)) {
                *out_x = x;
                *out_y = y;
                return 1;
            }
        }
    }
    return 0;
}

static int dos_expand_item_weight_template(
    const char *template_text, int32_t weight, char *out, size_t capacity)
{
    size_t i = 0u, used = 0u;
    if (!template_text || !out || capacity == 0u || weight < 0) return 0;
    out[0] = '\0';
    while (template_text[i]) {
        int variable = -1;
        if ((unsigned char)template_text[i] == 0x01u) {
            unsigned char encoded = (unsigned char)template_text[i + 1u];
            if (encoded < 0x20u) return 0;
            variable = (int)encoded - 0x20;
            i += 2u;
        } else if (template_text[i] == '.' && template_text[i + 1u] == 'Z') {
            unsigned token = 0u;
            for (size_t digit = 0u; digit < 3u; ++digit) {
                unsigned char ch = (unsigned char)template_text[i + 2u + digit];
                if (ch < '0' || ch > '9') return 0;
                token = token * 10u + (unsigned)(ch - '0');
            }
            variable = (int)token;
            i += 5u;
        }
        if (variable >= 0) {
            char number[16];
            int value, count;
            if (variable == 10) value = (int)(weight / 10);
            else if (variable == 11) value = (int)(weight % 10);
            else return 0;
            count = snprintf(number, sizeof(number), "%d", value);
            if (count <= 0 || (size_t)count >= sizeof(number) ||
                (size_t)count >= capacity - used) return 0;
            memcpy(out + used, number, (size_t)count);
            used += (size_t)count;
            out[used] = '\0';
        } else {
            unsigned char ch = (unsigned char)template_text[i++];
            if (ch < 0x20u || ch >= 0x7fu || used + 1u >= capacity)
                return 0;
            out[used++] = (char)ch;
            out[used] = '\0';
        }
    }
    return used != 0u;
}

static int dos_item_survey_string_pixels_check(
    const uint8_t *framebuffer, const uint8_t *font, const uint8_t *palette,
    int x, int baseline, const char *text, int color,
    int *out_checked, int *out_mismatches)
{
    int checked = 0, mismatches = 0;
    if (!framebuffer || !font || !palette || !text ||
        color < 0 || color >= 16) return 0;
    for (size_t i = 0; i < 32u && text[i]; ++i) {
        unsigned ch = (unsigned char)text[i];
        if (ch >= 128u) return 0;
        for (int row = 0; row < 5; ++row) {
            for (int column = 0; column < 5; ++column) {
                int px = x + (int)i * 6 + column;
                int py = baseline - 4 + row;
                if (!(font[row * 128 + ch] & (0x10u >> column)) ||
                    px < 0 || px >= M11_FB_WIDTH || py < 0 ||
                    py >= M11_FB_HEIGHT) continue;
                ++checked;
                mismatches += framebuffer[(size_t)py * M11_FB_WIDTH +
                    (size_t)px] != palette[color];
            }
        }
    }
    if (out_checked) *out_checked = checked;
    if (out_mismatches) *out_mismatches = mismatches;
    return checked > 0 && mismatches == 0;
}

static int dos_item_survey_image_pixels_match(
    const uint8_t *framebuffer, const DM2_V1_AssetLoader *loader,
    uint8_t category, uint8_t index, uint8_t field)
{
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_GdatRaw4BlitPlacement placement;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *pixels;
    int width = 0, height = 0, checked = 0, mismatches = 0;
    memset(&summary, 0, sizeof(summary));
    memset(&placement, 0, sizeof(placement));
    if (!framebuffer || !loader ||
        !dm2_v1_query_gdat_summary_image_receipt(
            loader, category, index, field, &summary) || !summary.accepted ||
        summary.colors != 16u ||
        (summary.metadata.bits_per_pixel != 4u &&
         summary.metadata.bits_per_pixel != 8u)) return 0;
    pixels = dm2_v1_asset_load_image_field(
        loader, category, index, field, &width, &height, &format);
    if (!pixels) return 0;
    if (width <= 0 || height <= 0 ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_IMG9) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x1f9u, width, height, &placement) ||
        placement.source_x < 0 || placement.source_y < 0 ||
        placement.destination.x < 0 || placement.destination.y < 0 ||
        placement.destination.w <= 0 || placement.destination.h <= 0 ||
        placement.source_x + placement.destination.w > width ||
        placement.source_y + placement.destination.h > height ||
        placement.destination.x + placement.destination.w > M11_FB_WIDTH ||
        placement.destination.y + placement.destination.h > M11_FB_HEIGHT) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    for (int y = 0; y < placement.destination.h; ++y) {
        for (int x = 0; x < placement.destination.w; ++x) {
            uint8_t index_pixel = pixels[(size_t)(placement.source_y + y) *
                (size_t)width + (size_t)(placement.source_x + x)];
            uint8_t expected;
            if (index_pixel == 0x0cu) continue;
            ++checked;
            if (summary.metadata.bits_per_pixel == 4u && index_pixel >= 16u) {
                ++mismatches;
                continue;
            }
            expected = summary.metadata.bits_per_pixel == 8u
                ? index_pixel : summary.palette16[index_pixel];
            mismatches += framebuffer[
                (size_t)(placement.destination.y + y) * M11_FB_WIDTH +
                (size_t)(placement.destination.x + x)] != expected;
        }
    }
    dm2_v1_asset_free_pixels(pixels);
    return checked > 0 && mismatches == 0;
}

static int dos_item_survey_icon_pixels_check(
    const uint8_t *framebuffer, const DM2_V1_AssetLoader *loader,
    const DM2_V1_RuntimeItemSurveySource *source,
    uint8_t *out_rendered_field)
{
    uint16_t dbspec = 0u;
    unsigned frame_count;
    if (out_rendered_field) *out_rendered_field = 0xffu;
    if (!framebuffer || !loader || !source || !source->valid) return 0;
    if (source->image_field == 0xffu) return 0;
    if (!dm2_v1_query_gdat_entry_data_index(
            loader, source->category, source->item_type,
            DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 6, &dbspec)) {
        int matched = dos_item_survey_image_pixels_match(
            framebuffer, loader, source->category, source->item_type,
            source->image_field);
        if (matched && out_rendered_field)
            *out_rendered_field = source->image_field;
        return matched;
    }
    frame_count = (dbspec & 0x001fu) + 1u;
    if (frame_count == 1u || ((dbspec >> 8) & 0x1fu) != 1u) {
        int matched = dos_item_survey_image_pixels_match(
            framebuffer, loader, source->category, source->item_type,
            source->image_field);
        if (matched && out_rendered_field)
            *out_rendered_field = source->image_field;
        return matched;
    }
    for (unsigned frame = 0u; frame <= frame_count + 1u; ++frame) {
        unsigned field = 0x18u + frame;
        if (field > 0xffu) break;
        if (dos_item_survey_image_pixels_match(
                framebuffer, loader, source->category, source->item_type,
                (uint8_t)field)) {
            if (out_rendered_field) *out_rendered_field = (uint8_t)field;
            return 1;
        }
    }
    return 0;
}

static int dos_item_survey_bar_text_covers(
    const uint8_t *font, const DM2_V1_InterfaceRect *expanded,
    const DM2_V1_RuntimeItemSurveyBar *bar, int x, int y)
{
    const unsigned char glyphs[3] = {bar->rune, 0x60u, 0x65u};
    const int glyph_x[3] = {
        expanded->x - 9,
        expanded->x + 3,
        expanded->x + expanded->w - 8
    };
    const int baseline = expanded->y + expanded->h - 3;
    for (int glyph = 0; glyph < 3; ++glyph) {
        unsigned ch = glyphs[glyph];
        for (int row = 0; row < 5; ++row) {
            uint8_t bits = font[row * 128 + ch];
            for (int col = 0; col < 5; ++col) {
                if (!(bits & (0x10u >> col))) continue;
                int px = glyph_x[glyph] + col;
                int py = baseline - 4 + row;
                if ((x == px && y == py) ||
                    (y == py + 1 && (x == px || x == px + 1)))
                    return 1;
            }
        }
    }
    return 0;
}

static int dos_item_survey_stat_bar_pixels_check(
    DM2_V1_BootProfile *profile, const uint8_t *framebuffer,
    const DM2_V1_RuntimeItemSurveySource *source)
{
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    DM2_V1_InterfacePalette palette;
    if (!profile || !framebuffer || !source || source->stat_bar_count > 2u ||
        !dm2_v1_boot_interface_font_table(profile, &font, &font_hash) ||
        !font || !font_hash ||
        !dm2_v1_boot_interface_palette(profile, &palette)) return 0;
    for (uint8_t index = 0u; index < source->stat_bar_count; ++index) {
        const DM2_V1_RuntimeItemSurveyBar *bar = &source->stat_bars[index];
        DM2_V1_InterfaceRect expanded;
        DM2_V1_InterfaceRect filled;
        int32_t ratio;
        int checked = 0;
        memset(&expanded, 0, sizeof(expanded));
        memset(&filled, 0, sizeof(filled));
        if (bar->max_value <= 0 || bar->value <= 0) return 0;
        ratio = (int32_t)bar->value * 10000 / bar->max_value;
        if (ratio > 10000) ratio = 10000;
        if (!dm2_v1_boot_query_scale_rect(
                profile, bar->rect_id, 10000, 10000, &expanded) ||
            !dm2_v1_boot_query_scale_rect(
                profile, bar->rect_id, (int)ratio, 10000, &filled) ||
            expanded.w <= 0 || expanded.h <= 0 ||
            filled.w < 0 || filled.h <= 0 ||
            expanded.x < 0 || expanded.y < 0 ||
            filled.x < 0 || filled.y < 0 ||
            expanded.x + expanded.w + 2 > M11_FB_WIDTH ||
            expanded.y + expanded.h + 2 > M11_FB_HEIGHT ||
            filled.x + filled.w > M11_FB_WIDTH ||
            filled.y + filled.h > M11_FB_HEIGHT) {
            fprintf(stderr,
                    "item survey stat bar %u geometry failed: rect=%u value=%d/%d ratio=%d full=%d,%d %dx%d fill=%d,%d %dx%d\n",
                    index, bar->rect_id, bar->value, bar->max_value,
                    (int)ratio, expanded.x, expanded.y,
                    expanded.w, expanded.h,
                    filled.x, filled.y, filled.w, filled.h);
            return 0;
        }
        for (int y = expanded.y; y < expanded.y + expanded.h + 2; ++y) {
            for (int x = expanded.x; x < expanded.x + expanded.w + 2; ++x) {
                int expected_set = 0;
                uint8_t expected = 0u;
                if (x >= expanded.x + 2 &&
                    x < expanded.x + 2 + expanded.w &&
                    y >= expanded.y + 2 &&
                    y < expanded.y + 2 + expanded.h) {
                    expected_set = 1;
                    expected = palette.palette16[0];
                }
                if (x >= filled.x && x < filled.x + filled.w &&
                    y >= filled.y && y < filled.y + filled.h) {
                    expected_set = 1;
                    expected = palette.palette16[bar->color & 0x0fu];
                }
                {
                    int remainder_start = filled.x + filled.w;
                    int remainder_end = expanded.x + expanded.w;
                    if (remainder_start < remainder_end &&
                        x >= remainder_start && x < remainder_end &&
                        y >= expanded.y &&
                        y < expanded.y + expanded.h) {
                        expected_set = 1;
                        expected = palette.palette16[1];
                    }
                }
                if (!expected_set || dos_item_survey_bar_text_covers(
                        font, &expanded, bar, x, y)) continue;
                uint8_t actual = framebuffer[(size_t)y * M11_FB_WIDTH +
                                             (size_t)x];
                if (actual != expected) {
                    fprintf(stderr,
                            "item survey stat bar %u mismatch at %d,%d: got=%u expected=%u value=%d/%d rect=%u\n",
                            index, x, y, actual, expected, bar->value,
                            bar->max_value, bar->rect_id);
                    return 0;
                }
                ++checked;
            }
        }
        if (checked == 0) {
            fprintf(stderr,
                    "item survey stat bar %u had no unmasked pixels: rect=%u full=%d,%d %dx%d fill=%d,%d %dx%d\n",
                    index, bar->rect_id, expanded.x, expanded.y,
                    expanded.w, expanded.h, filled.x, filled.y,
                    filled.w, filled.h);
            return 0;
        }
    }
    return 1;
}

static int dos_inventory_item_survey_check(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    const DM2_V1_AssetLoader *loader, uint8_t *framebuffer,
    uint32_t expected_item)
{
    DM2_V1_RuntimeItemSurveySource source;
    DM2_V1_GdatNameReceipt item_name;
    DM2_V1_GdatTextReceipt weight_template;
    DM2_V1_GdatRaw4BlitPlacement eye, name_anchor, weight_anchor;
    DM2_V1_InterfaceRect viewport;
    uint8_t page[M11_FB_WIDTH * M11_FB_HEIGHT] = {0};
    DM2_V1_InterfacePalette palette;
    DM2_ImageFormat eye_format = DM2_IMG_FMT_UNKNOWN;
    const uint8_t *font = NULL;
    uint8_t *eye_pixels = NULL;
    uint32_t font_hash = 0u;
    char expected_weight[DM2_V1_CMDSTR_TEXT_CAP];
    uint8_t rendered_image_field = 0xffu;
    int name_checked = 0, name_mismatches = 0;
    int weight_checked = 0, weight_mismatches = 0;
    int eye_width = 0, eye_height = 0;
    int eye_x, eye_y, pressed = 0;

    memset(&source, 0, sizeof(source));
    memset(&item_name, 0, sizeof(item_name));
    memset(&weight_template, 0, sizeof(weight_template));
    memset(&eye, 0, sizeof(eye));
    memset(&name_anchor, 0, sizeof(name_anchor));
    memset(&weight_anchor, 0, sizeof(weight_anchor));
    if (!view || !profile || !loader || !framebuffer ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport) ||
        viewport.x < 0 || viewport.y < 0 ||
        viewport.x + 224 > M11_FB_WIDTH ||
        viewport.y + 136 > M11_FB_HEIGHT ||
        dm2_v1_runtime_get_leader_hand_object() != expected_item ||
        !dm2_v1_runtime_get_leader_hand_item_survey_source(&source) ||
        !source.valid || source.source_record != expected_item ||
        !source.name_valid || source.name[0] == '\0' || !source.weight_valid ||
        !dm2_v1_query_gdat_item_name_receipt(
            loader, source.category, source.item_type, &item_name) ||
        !item_name.accepted ||
        strcmp(source.name, item_name.text) != 0 ||
        !dm2_v1_query_gdat_text_receipt(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x1f,
            &weight_template) || !weight_template.accepted ||
        !dos_expand_item_weight_template(weight_template.text,
            source.weight_tenths, expected_weight, sizeof(expected_weight)) ||
        !(eye_pixels = dm2_v1_asset_load_image_field(
              loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x21,
              &eye_width, &eye_height, &eye_format)) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x222u, eye_width, eye_height, &eye) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x1fau,
            (int)(strlen(source.name) * 6u) - 1, 5, &name_anchor) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x22cu, 1, 1, &weight_anchor) ||
        !dm2_v1_boot_interface_font_table(profile, &font, &font_hash) ||
        !font || !font_hash ||
        !dm2_v1_boot_interface_palette(profile, &palette)) {
        dm2_v1_asset_free_pixels(eye_pixels);
        return 0;
    }
    dm2_v1_asset_free_pixels(eye_pixels);
    if (eye_width <= 0 || eye_height <= 0 || eye_format == DM2_IMG_FMT_UNKNOWN)
        return 0;

    eye_x = viewport.x + eye.destination.x + 1;
    eye_y = viewport.y + eye.destination.y + 1;
    if (M11_GameView_HandlePointerButton(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || !view->dm2State.inventoryEyeHeld) return 0;
    pressed = 1;
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    /* Survey checks below use source-page coordinates. Preserve their
     * source stride while extracting the DOS viewport from the screen. */
    for (int row = 0; row < 136; ++row)
        memcpy(page + (size_t)row * M11_FB_WIDTH,
               framebuffer + (size_t)(viewport.y + row) * M11_FB_WIDTH +
                   viewport.x, 224u);
    if (dm2_v1_runtime_get_leader_hand_object() != expected_item ||
        !dos_item_survey_icon_pixels_check(
            page, loader, &source, &rendered_image_field) ||
        !dos_item_survey_string_pixels_check(
            page, font, palette.palette16,
            name_anchor.destination.x, name_anchor.destination.y + 4,
            source.name, 13, &name_checked, &name_mismatches)) {
        fprintf(stderr,
                "DM2 item survey icon/name pixels: icon matched=%d name checked=%d mismatches=%d\n",
                dos_item_survey_icon_pixels_check(
                    page, loader, &source, &rendered_image_field),
                name_checked, name_mismatches);
        goto done;
    }
    {
        size_t cursor = 0u, text_length = strlen(expected_weight);
        int line = 0;
        while (cursor < text_length) {
            size_t end = text_length;
            char segment[19];
            size_t segment_length;
            int checked = 0, mismatches = 0;
            if (end - cursor > 18u) {
                end = cursor + 17u;
                while (end > cursor && expected_weight[end] != ' ') --end;
                if (end == cursor) goto done;
            }
            segment_length = end - cursor;
            if (segment_length == 0u || segment_length >= sizeof(segment))
                goto done;
            memcpy(segment, expected_weight + cursor, segment_length);
            segment[segment_length] = '\0';
            if (!dos_item_survey_string_pixels_check(
                    page, font, palette.palette16,
                    weight_anchor.destination.x,
                    weight_anchor.destination.y + line * 7,
                    segment, 13, &checked, &mismatches)) {
                fprintf(stderr,
                        "DM2 item survey weight pixels: line=%d checked=%d mismatches=%d\n",
                        line, checked, mismatches);
                goto done;
            }
            weight_checked += checked;
            weight_mismatches += mismatches;
            cursor = end;
            while (cursor < text_length && expected_weight[cursor] == ' ')
                ++cursor;
            ++line;
        }
    }
    if (source.stat_bar_count > 0u &&
        !dos_item_survey_stat_bar_pixels_check(profile, page, &source)) {
        fprintf(stderr, "DOS survey bar pixel check failed for %u bars\n",
                source.stat_bar_count);
        goto done;
    }
    if (!weight_checked || weight_mismatches ||
        M11_GameView_HandlePointerButtonRelease(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || view->dm2State.inventoryEyeHeld ||
        dm2_v1_runtime_get_leader_hand_object() != expected_item) goto done;
    pressed = 0;
    printf("PASS: authentic DM2 DOS item survey matches GDAT frame 0x%02x (selected 0x%02x), name/weight, %u stat bars, and preserves held item\n",
           rendered_image_field, source.image_field, source.stat_bar_count);
    return 1;

done:
    if (pressed)
        (void)M11_GameView_HandlePointerButtonRelease(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    return 0;
}

static int dos_scroll_linebreak(const char *text, int *position,
                                int max_width, char out_line[200])
{
    int pos, width = 0, output = 0, last_space = -1;
    int output_at_space = 0;
    if (!text || !position || !out_line || max_width <= 0 || *position < 0)
        return 0;
    pos = *position;
    out_line[0] = '\0';
    for (;;) {
        unsigned char ch = (unsigned char)text[pos];
        if (ch == '\0' || ch == '\n') break;
        if (ch == ' ') {
            last_space = pos;
            output_at_space = output;
        }
        if (width + 6 > max_width) {
            if (last_space >= 0) {
                *position = last_space + 1;
                out_line[output_at_space] = '\0';
                return output_at_space == 0 ? 0 : output_at_space * 6 - 1;
            }
            if (output == 0) return 0;
            *position = pos;
            return width;
        }
        if (width == 0) width = -1;
        width += 6;
        out_line[output++] = (char)ch;
        ++pos;
        out_line[output] = '\0';
    }
    *position = pos;
    return width;
}

static int dos_scroll_text_pixels_check(
    const uint8_t *framebuffer, const uint8_t *font, const uint8_t *palette,
    const DM2_V1_InterfaceRect *text_rect, int center_x, int first_y,
    const char *text, int *out_checked, int *out_mismatches)
{
    int position = 0, checked = 0, mismatches = 0;
    if (out_checked) *out_checked = 0;
    if (out_mismatches) *out_mismatches = 0;
    if (!framebuffer || !font || !palette || !text_rect || !text ||
        text_rect->w <= 0 || text_rect->h <= 0) return 0;
    while (text[position]) {
        char line[200];
        int previous_position = position;
        int width = dos_scroll_linebreak(
            text, &position, text_rect->w, line);
        size_t length = strlen(line);
        int start_x = center_x - width / 2;
        for (size_t i = 0u; i < length; ++i) {
            unsigned ch = (unsigned char)line[i];
            if (ch >= 128u) return 0;
            for (int row = 0; row < 5; ++row) {
                uint8_t bits = font[row * 128 + ch];
                for (int col = 0; col < 5; ++col) {
                    int px = start_x + (int)i * 6 + col;
                    int py = first_y - 4 + row;
                    if (!(bits & (0x10u >> col)) || px < 0 ||
                        px >= M11_FB_WIDTH || py < 0 ||
                        py >= M11_FB_HEIGHT) continue;
                    ++checked;
                    if (framebuffer[(size_t)py * M11_FB_WIDTH +
                                    (size_t)px] != palette[0])
                        ++mismatches;
                }
            }
        }
        first_y += 7;
        if (text[position] == '\n') ++position;
        else if (!text[position]) break;
        if (position == previous_position) return 0;
    }
    if (out_checked) *out_checked = checked;
    if (out_mismatches) *out_mismatches = mismatches;
    return checked != 0 && mismatches == 0;
}

static int dos_inventory_scroll_survey_check(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    const DM2_V1_AssetLoader *loader, uint8_t *framebuffer,
    uint32_t expected_scroll, uint32_t restore_hand)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *runtime_loader = NULL;
    DM2_V1_RuntimeScrollSurveySource source;
    DM2_V1_GdatRaw4BlitPlacement eye;
    DM2_V1_InterfaceRect text_anchor, text_rect;
    DM2_V1_InterfaceRect text_anchor_rect;
    DM2_V1_InterfaceRect viewport;
    DM2_V1_BootExpandedRectReceipt text_rect_raw4;
    DM2_V1_InterfacePalette palette;
    DM2_ImageFormat eye_format = DM2_IMG_FMT_UNKNOWN;
    const uint8_t *font = NULL;
    uint8_t *eye_pixels = NULL;
    uint32_t font_hash = 0u;
    int eye_width = 0, eye_height = 0, pressed = 0, ok = 0;
    int checked = 0, mismatches = 0;
    int first_y, line_count = 0;
    int scanned = 0, resolvable = 0;
    int phase = 0;
    int16_t eye_x, eye_y;
    uint16_t selected = 0u;

    memset(&source, 0, sizeof(source));
    memset(&eye, 0, sizeof(eye));
    memset(&text_anchor, 0, sizeof(text_anchor));
    memset(&text_rect, 0, sizeof(text_rect));
    memset(&text_anchor_rect, 0, sizeof(text_anchor_rect));
    memset(&text_rect_raw4, 0, sizeof(text_rect_raw4));
    if (!view || !profile || !loader || !framebuffer ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport)) goto done;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &runtime_loader) || !dungeon || !pools ||
        runtime_loader != loader || pools->pools[7].record_count <= 0) {
        fputs("DM2 scroll setup failed: no live record/dungeon context\n",
              stderr);
        goto done;
    }
    if (!dm2_v1_boot_interface_font_table(profile, &font, &font_hash) ||
        !font || !font_hash ||
        !dm2_v1_boot_interface_palette(profile, &palette)) {
        fputs("DM2 scroll setup failed: DOS font or palette unavailable\n",
              stderr);
        goto done;
    }
    if (!dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 0x230u, 1, 1, &text_anchor_rect) ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            profile, 0x1eeu, &text_rect_raw4) || !text_rect_raw4.valid) {
        fputs("DM2 scroll setup failed: RAW4 scroll text rect unavailable\n",
              stderr);
        goto done;
    }
    text_anchor.x = text_anchor_rect.x + viewport.x;
    text_anchor.y = text_anchor_rect.y + viewport.y;
    text_rect = text_rect_raw4.rect;
    text_rect.x += viewport.x;
    text_rect.y += viewport.y;
    phase = 1;
    eye_pixels = dm2_v1_asset_load_image_field(
        loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x21,
        &eye_width, &eye_height, &eye_format);
    if (!eye_pixels ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x222u, eye_width, eye_height, &eye)) goto done;
    if (eye_width <= 0 || eye_height <= 0 ||
        eye_format == DM2_IMG_FMT_UNKNOWN) goto done;
    phase = 2;
    dm2_v1_asset_free_pixels(eye_pixels);
    eye_pixels = NULL;
    eye_x = (int16_t)(viewport.x + eye.destination.x + 1);
    eye_y = (int16_t)(viewport.y + eye.destination.y + 1);

    if (expected_scroll != 0u && expected_scroll != 0xffffu) {
        if (dm2_v1_record_handle_pool((int16_t)expected_scroll) != 7 ||
            dm2_v1_runtime_set_leader_hand_object(expected_scroll) != 0 ||
            !dm2_v1_runtime_get_leader_hand_scroll_survey_source(&source))
            goto done;
        selected = (uint16_t)expected_scroll;
    } else {
        phase = 3;
        for (int index = 0; index < pools->pools[7].record_count; ++index) {
            uint16_t handle = (uint16_t)(0x1c00u | (uint16_t)index);
            int set_result;
            if (!dm2_v1_record_pool_address(pools, (int16_t)handle)) continue;
            set_result = dm2_v1_runtime_set_leader_hand_object(handle);
            if (set_result != 0) continue;
            ++scanned;
            memset(&source, 0, sizeof(source));
            if (dm2_v1_runtime_get_leader_hand_scroll_survey_source(&source)) {
                ++resolvable;
                selected = handle;
                break;
            }
        }
    }
    if (selected == 0u || !source.valid || source.source_record != selected ||
        (source.text_source > 1u) || source.text[0] == '\0') goto done;
    phase = 4;

    if (M11_GameView_HandlePointerButton(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || !view->dm2State.inventoryEyeHeld)
        goto done;
    pressed = 1;
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    phase = 5;
    if (dm2_v1_runtime_get_leader_hand_object() != selected) goto done;

    for (size_t i = 0u; source.text[i]; ++i)
        if (source.text[i] == '\n') ++line_count;
    if (source.text[strlen(source.text) - 1u] != '\n') ++line_count;
    else if (strlen(source.text) > 1u &&
             source.text[strlen(source.text) - 2u] == '\n') --line_count;
    if (line_count <= 0 || text_anchor.x < 0 || text_anchor.y < 0 ||
        text_anchor.x >= M11_FB_WIDTH || text_anchor.y >= M11_FB_HEIGHT ||
        text_rect.w <= 0 || text_rect.h <= 0) {
        fprintf(stderr,
                "DM2 scroll geometry invalid: lines=%d anchor=%d,%d rect=%dx%d text=%zu\n",
                line_count, text_anchor.x, text_anchor.y,
                text_rect.w, text_rect.h, strlen(source.text));
        goto done;
    }
    first_y = text_anchor.y - (((7 * line_count - 1 - 1) >> 1) - 6);
    if (!dos_scroll_text_pixels_check(
            framebuffer, font, palette.palette16, &text_rect,
            text_anchor.x, first_y, source.text, &checked, &mismatches)) {
        fprintf(stderr,
                "DM2 scroll survey text pixels failed: record=%04x source=%u index=%u lines=%d checked=%d mismatches=%d\n",
                selected, source.text_source, source.text_index, line_count,
                checked, mismatches);
        goto done;
    }
    phase = 6;
    if (M11_GameView_HandlePointerButtonRelease(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || view->dm2State.inventoryEyeHeld)
        goto done;
    pressed = 0;
    ok = 1;
    printf("PASS: authentic DM2 DOS DB7 scroll %04x text source %u index %u drew %d source-font pixels\n",
           selected, source.text_source, source.text_index, checked);

done:
    if (!ok)
        fprintf(stderr,
                "DM2 scroll diagnostic: phase=%d pool7=%d scanned=%d resolved=%d selected=%04x valid=%u text-source=%u index=%u msglen=%zu pressed=%d\n",
                phase,
                pools ? pools->pools[7].record_count : -1, scanned,
                resolvable, selected, source.valid, source.text_source,
                source.text_index, strlen(source.text), pressed);
    dm2_v1_asset_free_pixels(eye_pixels);
    if (pressed)
        (void)M11_GameView_HandlePointerButtonRelease(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (restore_hand <= 0xffffu)
        (void)dm2_v1_runtime_set_leader_hand_object(restore_hand);
    return ok;
}

static int dos_inventory_bones_survey_check(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    const DM2_V1_AssetLoader *loader, uint8_t *framebuffer,
    uint32_t restore_hand)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *runtime_loader = NULL;
    DM2_V1_SourceItemNameReceipt item_name;
    DM2_V1_RuntimeItemSurveySource source;
    DM2_V1_GdatRaw4BlitPlacement eye, name_anchor;
    DM2_V1_InterfaceRect viewport;
    DM2_V1_InterfacePalette palette;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint16_t selected = 0u;
    uint16_t selected_owner = 0u;
    int eye_width = 0, eye_height = 0, eye_x, eye_y, pressed = 0;
    DM2_ImageFormat eye_format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *eye_pixels = NULL;
    int checked = 0, mismatches = 0, ok = 0;

    memset(&item_name, 0, sizeof(item_name));
    memset(&source, 0, sizeof(source));
    memset(&eye, 0, sizeof(eye));
    memset(&name_anchor, 0, sizeof(name_anchor));
    if (!view || !profile || !loader || !framebuffer ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &runtime_loader) || !pools ||
        runtime_loader != loader || !dm2_v1_boot_interface_font_table(
            profile, &font, &font_hash) || !font || !font_hash ||
        !dm2_v1_boot_interface_palette(profile, &palette)) return 0;

    for (int db = 5; db <= 10 && selected == 0u; ++db) {
        const DM2_V1_RecordPool *pool = &pools->pools[db];
        if (pool->record_count <= 0) continue;
        for (int index = 0; index < pool->record_count && index < 0x400;
             ++index) {
            uint16_t handle = (uint16_t)(((uint16_t)db << 10) |
                                         (uint16_t)index);
            const uint8_t *record = dm2_v1_record_pool_address(
                pools, (int16_t)handle);
            if (!record || !dm2_v1_query_source_item_name_receipt(
                    handle, pools, loader, &item_name) ||
                !item_name.accepted || item_name.cls1 != 0x15u ||
                item_name.cls2 != 0u) continue;
            uint16_t w2 = (uint16_t)(record[2] |
                                     ((uint16_t)record[3] << 8));
            uint16_t owner = (uint16_t)(w2 >> 14);
            if (dm2_v1_runtime_set_leader_hand_object(handle) != 0 ||
                !dm2_v1_runtime_get_leader_hand_item_survey_source(&source) ||
                !source.valid || !source.name_valid || source.name[0] == '\0' ||
                source.source_record != handle ||
                source.champion_bones_owner_valid !=
                    (owner < (uint16_t)dm2_v1_runtime_get_champion_count()) ||
                (source.champion_bones_owner_valid &&
                 source.champion_bones_owner != owner)) goto done;
            selected = handle;
            selected_owner = owner;
            break;
        }
    }
    if (selected == 0u) {
        puts("SKIP: authenticated DM2 DOS media has no cls1=0x15/cls2=0 bones survey record");
        ok = 1;
        goto done;
    }
    eye_pixels = dm2_v1_asset_load_image_field(
        loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x21,
        &eye_width, &eye_height, &eye_format);
    if (!eye_pixels || eye_width <= 0 || eye_height <= 0 ||
        eye_format == DM2_IMG_FMT_UNKNOWN ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x222u, eye_width, eye_height, &eye) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x1fau, (int)(strlen(source.name) * 6u) - 1,
            5, &name_anchor)) goto done;
    dm2_v1_asset_free_pixels(eye_pixels);
    eye_pixels = NULL;
    eye_x = viewport.x + eye.destination.x + 1;
    eye_y = viewport.y + eye.destination.y + 1;
    if (M11_GameView_HandlePointerButton(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || !view->dm2State.inventoryEyeHeld)
        goto done;
    pressed = 1;
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dos_item_survey_string_pixels_check(
            framebuffer, font, palette.palette16,
            viewport.x + name_anchor.destination.x,
            viewport.y + name_anchor.destination.y + 4,
            source.name, 13, &checked, &mismatches) ||
        dm2_v1_runtime_get_leader_hand_object() != selected) goto done;
    if (M11_GameView_HandlePointerButtonRelease(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || view->dm2State.inventoryEyeHeld)
        goto done;
    pressed = 0;
    printf("PASS: authentic DM2 DOS bones %04x keeps GDAT name and owner %u; %d source-font pixels rendered\n",
           selected, selected_owner, checked);
    ok = 1;

done:
    dm2_v1_asset_free_pixels(eye_pixels);
    if (pressed)
        (void)M11_GameView_HandlePointerButtonRelease(
            view, eye_x, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)dm2_v1_runtime_set_leader_hand_object(restore_hand);
    if (!ok) fputs("FAIL: DM2 DOS bones item survey did not preserve source identity or render the GDAT name\n", stderr);
    return ok;
}

static int dos_inventory_option_pixels(
    DM2_V1_BootProfile *profile, const DM2_V1_InterfaceRect *name_rect,
    size_t name_length, int next_champion, uint16_t active_mask,
    const uint8_t *framebuffer)
{
    static const struct { uint8_t entry; uint16_t rect, mask; } options[] = {
        {0x11u, 0x238u, 0x10u}, {0x13u, 0x267u, 0x01u},
        {0x0fu, 0x232u, 0x08u}, {0x0du, 0x234u, 0x04u},
        {0x0bu, 0x236u, 0x02u}
    };
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_InterfaceRect viewport;
    if (!loader || !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport)) return 0;
    for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i) {
        DM2_V1_QueryGdatSummaryImageReceipt summary;
        DM2_V1_GdatRaw4BlitPlacement placement;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        int width = 0, height = 0, checked = 0;
        int entry = options[i].entry +
            ((active_mask & options[i].mask) != 0u ? 1 : 0);
        uint8_t *pixels;
        if (next_champion != 0 && i >= 1u && i <= 3u) continue;
        memset(&summary, 0, sizeof(summary));
        memset(&placement, 0, sizeof(placement));
        if (!dm2_v1_query_gdat_summary_image_receipt(loader,
                DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, entry, &summary) ||
            !summary.accepted || summary.colors != 16u) return 0;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, entry,
            &width, &height, &format);
        if (!pixels) return 0;
        if (!dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                loader, options[i].rect, width, height, &placement) ||
            placement.source_x < 0 || placement.source_y < 0 ||
            placement.source_x + placement.destination.w > width ||
            placement.source_y + placement.destination.h > height) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        for (int y = 0; y < placement.destination.h; ++y)
            for (int x = 0; x < placement.destination.w; ++x) {
                int px = placement.destination.x + x;
                int py = placement.destination.y + y;
                uint8_t index = pixels[(placement.source_y + y) * width +
                                       placement.source_x + x];
                /* The name pass follows the option pictures. */
                if (px >= name_rect->x - 1 &&
                    px < name_rect->x + (int)name_length * 6 &&
                    py >= name_rect->y - 1 && py < name_rect->y + 7) continue;
                if (px < 0 || px >= M11_FB_WIDTH || py < 0 ||
                    py >= M11_FB_HEIGHT || index >= 16u ||
                    framebuffer[(py + viewport.y) * M11_FB_WIDTH +
                                px + viewport.x] != summary.palette16[index]) {
                    dm2_v1_asset_free_pixels(pixels);
                    return 0;
                }
                ++checked;
            }
        dm2_v1_asset_free_pixels(pixels);
        if (!checked) return 0;
    }
    return 1;
}

static int dos_inventory_name_pixels(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    uint8_t *framebuffer, uint16_t expected_active_mask)
{
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_InterfacePalette palette;
    DM2_V1_InterfaceActionTable actions;
    DM2_V1_InterfaceRect rect, viewport;
    const uint8_t *font = NULL;
    uint8_t colors[16], mask[7][175] = {{0}};
    uint32_t hash = 0;
    char name[30] = {0};
    size_t n = 0;
    int champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    int checked = 0, event_hero, next_champion;
    if (!view || !profile || !framebuffer || !view->inventoryPanelActive ||
        !dm2_v1_runtime_get_inventory_name_source_state(
            &event_hero, &next_champion) ||
        champion < 0 || !dm2_v1_runtime_get_source_hero_state(
            (uint8_t)champion, &hero) ||
        !dm2_v1_boot_interface_font_table(profile, &font, &hash) || !hash ||
        !dm2_v1_boot_interface_palette(profile, &palette) ||
        !dm2_v1_boot_interface_action_table(profile, &actions)) return 0;
    memcpy(colors, palette.palette16, sizeof(colors));
    if (!dm2_v1_interface_action_table_remap_palette(
            &actions, colors, 16u, 0u, -1, -1)) return 0;
    for (size_t i = 0; i < sizeof(hero.name1) && hero.name1[i]; ++i)
        name[n++] = hero.name1[i];
    if (!n) return 0;
    if (hero.name2[0] != ',' && hero.name2[0] != ';' &&
        hero.name2[0] != '-') name[n++] = ' ';
    for (size_t i = 0; i < sizeof(hero.name2) && hero.name2[i]; ++i)
        name[n++] = hero.name2[i];
    for (size_t i = 0; i < n; ++i)
        if ((uint8_t)name[i] >= 128u) return 0;
    if (!dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 0x229u, (int)n * 6 - 1, 5, &rect) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport)) return 0;
    for (int pass = 0; pass < 3; ++pass)
        for (size_t i = 0; i < n; ++i)
            for (int row = 0; row < 6; ++row)
                for (int col = 0; col < 5; ++col)
                    if (font[row * 128 + (uint8_t)name[i]] & (0x10u >> col))
                        mask[row + (pass < 2)][i * 6 + col + (pass == 1)] =
                            pass < 2 ? 1u : 2u;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dos_inventory_option_pixels(profile, &rect, n, next_champion,
                                      expected_active_mask,
                                      framebuffer)) return 0;
    if (next_champion != 0) {
        for (int y = -1; y < 6; ++y)
            for (int x = -1; x < (int)n * 6; ++x) {
                int px = viewport.x + rect.x + x, py = viewport.y + rect.y + y;
                if (y >= 0 && x >= 0 && mask[y][x]) continue;
                if (px < 0 || px >= M11_FB_WIDTH || py < 0 ||
                    py >= M11_FB_HEIGHT ||
                    framebuffer[py * M11_FB_WIDTH + px] != colors[1])
                    return 0;
            }
    }
    for (int y = 0; y < 7; ++y)
        for (int x = 0; x < (int)n * 6 + 1; ++x) {
            int px = viewport.x + rect.x + x, py = viewport.y + rect.y + y;
            int foreground = champion == event_hero && next_champion == 0
                ? 9 : 15;
            if (!mask[y][x]) continue;
            if (px < 0 || px >= M11_FB_WIDTH || py < 0 ||
                py >= M11_FB_HEIGHT ||
                framebuffer[py * M11_FB_WIDTH + px] !=
                    colors[mask[y][x] == 2 ? foreground : 0]) return 0;
            ++checked;
        }
    if (!checked || view->dm2State.inventoryEyeHeld) return 0;
    /* v1e0228 (eye held) affects the eye glyph, not v1e100c's
     * CHARSHEET option bits. Exercise the presentation state separately. */
    view->dm2State.inventoryEyeHeld = 1;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    {
        int ok = dos_inventory_option_pixels(profile, &rect, n,
                                              next_champion,
                                              expected_active_mask, framebuffer);
        view->dm2State.inventoryEyeHeld = 0;
        M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        return ok;
    }
}

typedef struct {
    DM2_V1_EventClock clock;
    int refreshed_hero;
} DosOptionScriptFixture;

static int dos_option_script_bits(void *ctx, uint8_t mask)
{
    (void)ctx;
    return dm2_v1_runtime_add_charsheet_option_bits(mask);
}

static void dos_option_script_delay(void *ctx, uint8_t delay)
{
    ((DosOptionScriptFixture *)ctx)->clock.delay = delay;
}

static void dos_option_script_refresh(void *ctx, uint8_t hero)
{
    ((DosOptionScriptFixture *)ctx)->refreshed_hero = hero;
}

/* Exercise the source scripts against the selected live party and DOS
 * pictures. The terminal UI/queue operations remain outside this fixture. */
static int dos_option_script_pixels(M11_GameViewState *view,
    DM2_V1_BootProfile *profile, uint8_t *framebuffer, uint16_t sound_mask)
{
    const uint8_t events[] = {0x0b, 0x8e, 0x8c};
    const uint16_t masks[] = {2, 4, 8};
    DosOptionScriptFixture fixture;
    DM2_V1_ExecEventCallbacks callbacks;
    uint16_t expected = sound_mask, actual;
    memset(&fixture, 0, sizeof(fixture));
    memset(&callbacks, 0, sizeof(callbacks));
    callbacks.add_charsheet_option_bits = dos_option_script_bits;
    callbacks.set_delay = dos_option_script_delay;
    callbacks.refresh_stat = dos_option_script_refresh;
    for (size_t i = 0; i < sizeof(events); ++i) {
        fixture.clock.cursor = dm2_v1_option_event_script(events[i]);
        fixture.refreshed_hero = -1;
        if (!dm2_v1_event_clock_advance(&fixture.clock, 0, &callbacks, &fixture) ||
            fixture.refreshed_hero != 0 || fixture.clock.delay != 6 ||
            dm2_v1_event_clock_advance(&fixture.clock, 5, &callbacks, &fixture))
            return 0;
        expected |= masks[i];
        if (!dm2_v1_runtime_get_charsheet_option_mode_mask(&actual) ||
            actual != expected ||
            !dos_inventory_name_pixels(view, profile, framebuffer, actual))
            return 0;
        if (!dm2_v1_event_clock_advance(&fixture.clock, 1, &callbacks, &fixture) ||
            fixture.clock.cursor != NULL) return 0;
    }
    return 1;
}

static int dos_resume_option_mode_fixture(
    const char *archive, uint8_t *framebuffer)
{
    M11_GameViewState *view = NULL;
    M11_GameLaunchSpec spec;
    DM2_V1_BootProfile *profile = NULL;
    DM2_V1_BootStartupLaunch launch;
    char save_path[1024];
    int ok = 0;
    if (!archive || !framebuffer ||
        snprintf(save_path, sizeof(save_path), "%s::data/sksave1.dat",
                 archive) >= (int)sizeof(save_path)) return 0;
    view = calloc(1u, sizeof(*view));
    if (!view) return 0;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    for (int pressed = 0; pressed <= 1; ++pressed) {
        DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
        const DM2_V1_SksaveGameLoadOwner *source;
        uint8_t saved_mode_byte;
        uint16_t active_mask = 0xffffu;
        M11_GameView_Init(view);
        if (!M11_GameView_Start(view, &spec) ||
            !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile)) goto done;
        memset(&launch, 0, sizeof(launch));
        launch.profile = profile;
        if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path) ||
            !(candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
                profile->game_load_runtime_session_candidate) ||
            candidate->party.heros_in_party < 1 ||
            !(source = (const DM2_V1_SksaveGameLoadOwner *)
                profile->sksave_game_load_source)) {
            fprintf(stderr, "option fixture prepare failed pressed=%d\n", pressed);
            goto done;
        }
        saved_mode_byte = source->savegame_buffer[
            source->state.dungeon.words_big_endian ? 0x29 : 0x28];
        if (candidate->source_option_mode_a != (saved_mode_byte & 0x0fu) ||
            candidate->source_option_mode_b !=
                ((saved_mode_byte >> 4) & 0x0fu)) {
            fprintf(stderr, "option fixture saved word decode failed pressed=%d\n",
                    pressed);
            goto done;
        }
        /* Keep the retail SKSAVE immutable. Its authenticated candidate
         * supplies the whole scene; only w_28's two decoded nibbles are
         * selected for this source-state comparison. */
        candidate->source_option_mode_a = pressed ? 0u : 7u;
        candidate->source_option_mode_b = pressed ? 0u : 5u;
        if (!dm2_v1_boot_commit_sksave_resume_session(profile) ||
            !dm2_v1_runtime_get_charsheet_option_mode_mask(&active_mask) ||
            active_mask != (pressed ? 0x10u : 0u) ||
            !dm2_v1_runtime_select_status_champion(0)) {
            fprintf(stderr, "option fixture commit/select failed pressed=%d mask=%x\n",
                    pressed, active_mask);
            goto done;
        }
        view->dm2State.startup_menu_active = 0;
        view->dm2State.level_loaded = 1;
        view->inventoryPanelActive = 1;
        view->inventorySelectedSlot = 0;
        memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
        if (!dos_inventory_name_pixels(view, profile, framebuffer,
                                       pressed ? 0x10u : 0u)) {
            fprintf(stderr, "option fixture raster failed pressed=%d\n", pressed);
            goto done;
        }
        /* Exercise the source opcode-13 owner and its actual GDAT
         * pressed pictures, then verify the source selection reset. */
        if (!dos_option_script_pixels(view, profile, framebuffer, pressed ? 0x10u : 0u) ||
            dm2_v1_runtime_add_charsheet_option_bits(0x01u) != 0 ||
            !dm2_v1_runtime_get_charsheet_option_mode_mask(&active_mask) ||
            active_mask != ((pressed ? 0x10u : 0u) | 0x0fu) ||
            !dos_inventory_name_pixels(view, profile, framebuffer, active_mask) ||
            !dm2_v1_runtime_select_status_champion(-1) ||
            dm2_v1_runtime_add_charsheet_option_bits(1u) != -1 ||
            !dm2_v1_runtime_select_status_champion(0) ||
            !dm2_v1_runtime_get_charsheet_option_mode_mask(&active_mask) ||
            active_mask != (pressed ? 0x10u : 0u)) {
            fputs("option fixture mask or selection reset failed\n", stderr);
            goto done;
        }
        if (!pressed) {
            DM2_V1_DungeonInputOwner sound_owner;
            DM2_V1_GdatRaw4BlitPlacement icon;
            DM2_V1_QueryGdatSummaryImageReceipt icon_image;
            int sound_x = -1, sound_y = -1;
            const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
            DM2_V1_GdatRaw4BlitPlacement button;
            DM2_V1_InterfaceRect viewport;
            static uint8_t before_dialog[M11_FB_WIDTH * M11_FB_HEIGHT];
            DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
            uint8_t a, b;
            int w = 0, h = 0;
            uint8_t *image = dm2_v1_asset_load_image_field(loader, 0x1a, 0x87,
                                                            2, &w, &h, &format);
            if (!image) { fputs("sound dialog image unavailable\n", stderr); goto done; }
            dm2_v1_asset_free_pixels(image);
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, 5u, 224, 136, &viewport)) goto done;
            M11_GameView_Draw(view, before_dialog, M11_FB_WIDTH, M11_FB_HEIGHT);
            {
                DM2_V1_QueryGdatSummaryImageReceipt background;
                DM2_V1_GdatRaw4BlitPlacement placement;
                DM2_ImageFormat bg_format = DM2_IMG_FMT_UNKNOWN;
                int bw = 0, bh = 0, matched = 0, total = 0;
                uint8_t *pixels = dm2_v1_asset_load_image_field(loader,
                    DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0,
                    &bw, &bh, &bg_format);
                if (!pixels || !dm2_v1_query_gdat_summary_image_receipt(loader,
                        DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0, &background) ||
                    !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                        loader, 4u, bw, bh, &placement)) {
                    if (pixels) dm2_v1_asset_free_pixels(pixels);
                    goto done;
                }
                for (int y = 0; y < placement.destination.h; ++y)
                    for (int x = 0; x < placement.destination.w; ++x) {
                        int sx = placement.source_x + x, sy = placement.source_y + y;
                        int dx = viewport.x + placement.destination.x + x;
                        int dy = viewport.y + placement.destination.y + y;
                        if (sx < 0 || sx >= bw || sy < 0 || sy >= bh ||
                            dx < 0 || dx >= M11_FB_WIDTH ||
                            dy < 0 || dy >= M11_FB_HEIGHT) continue;
                        uint8_t index = pixels[sy * bw + sx];
                        uint8_t expected = background.metadata.bits_per_pixel == 8u
                            ? index : (index < 16u ? background.palette16[index] : 0u);
                        ++total;
                        if (before_dialog[dy * M11_FB_WIDTH + dx] == expected)
                            ++matched;
                    }
                dm2_v1_asset_free_pixels(pixels);
                if (!total || matched * 4 < total * 3) {
                    fprintf(stderr, "inventory backdrop: %d/%d pixels\n", matched, total);
                    goto done;
                }
            }
            /* The optional host sound dialog may use only icon pixels
             * unclaimed by the DOS source input table. */
            if (!dm2_v1_dungeon_input_owner_init(&sound_owner, profile->graphics_md5) ||
                !dm2_v1_query_gdat_summary_image_receipt(loader,
                    DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x11, &icon_image) ||
                !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(loader,
                    0x238, icon_image.metadata.width, icon_image.metadata.height, &icon))
                goto done;
            for (int iy = 0; iy < icon.destination.h && sound_x < 0; ++iy)
                for (int ix = 0; ix < icon.destination.w; ++ix) {
                    DM2_V1_DungeonInputReceipt route;
                    int x = viewport.x + icon.destination.x + ix;
                    int y = viewport.y + icon.destination.y + iy;
                    if (!dm2_v1_dungeon_input_owner_route_pc_view(&sound_owner,
                            DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                            (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                            NULL, NULL, &route) || !route.accepted) {
                        sound_x = x;
                        sound_y = y;
                        break;
                    }
                }
            if (sound_x < 0 || M11_GameView_HandlePointerButton(view, sound_x, sound_y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW || !view->dm2DosSoundDialogActive)
                { fputs("sound dialog open failed\n", stderr); goto done; }
            /* Rect 0x168 starts the text label after the eight controls.
             * Its background must come from the source dialogue picture. */
            {
                int unchanged = 0, sampled = 0;
                int bg_w = 0, bg_h = 0;
                DM2_V1_GdatRaw4BlitPlacement bg;
                DM2_V1_QueryGdatSummaryImageReceipt bg_summary;
                uint8_t *background = dm2_v1_asset_load_image_field(
                    loader, 0x1au, 0x87u, 0u, &bg_w, &bg_h, &format);
                if (!background ||
                    !dm2_v1_query_gdat_summary_image_receipt(
                        loader, 0x1au, 0x87u, 0u, &bg_summary) ||
                    !bg_summary.accepted ||
                    !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                        loader, 4u, bg_w, bg_h, &bg)) {
                    if (background) dm2_v1_asset_free_pixels(background);
                    goto done;
                }
                if (!dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                        loader, 0x168u, w, h, &button)) {
                    dm2_v1_asset_free_pixels(background);
                    goto done;
                }
                M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
                for (int y = 0; y < viewport.y; ++y)
                    for (int x = 0; x < 160; ++x)
                        if (framebuffer[y * M11_FB_WIDTH + x] !=
                            before_dialog[y * M11_FB_WIDTH + x]) {
                            fputs("sound dialog overwrote the status area\n", stderr);
                            dm2_v1_asset_free_pixels(background);
                            goto done;
                        }
                {
                    int matching = 0, total = 0;
                    for (int py = 0; py < bg.destination.h; ++py)
                        for (int px = 0; px < bg.destination.w; ++px) {
                            int x = viewport.x + bg.destination.x + px;
                            int y = viewport.y + bg.destination.y + py;
                            int sx = bg.source_x + px;
                            int sy = bg.source_y + py;
                            if (x < 0 || x >= M11_FB_WIDTH || y < 0 ||
                                y >= M11_FB_HEIGHT || sx < 0 || sx >= bg_w ||
                                sy < 0 || sy >= bg_h) continue;
                            uint8_t src = background[sy * bg_w + sx];
                            uint8_t expected =
                                bg_summary.metadata.bits_per_pixel == 8u ? src :
                                (src < 16u ? bg_summary.palette16[src] : 0u);
                            ++total;
                            if (framebuffer[y * M11_FB_WIDTH + x] == expected)
                                ++matching;
                        }
                    if (!total || matching * 4 < total * 3) {
                        fprintf(stderr, "sound dialog backdrop: %d/%d pixels\n",
                                matching, total);
                        dm2_v1_asset_free_pixels(background);
                        goto done;
                    }
                }
                for (int py = 0; py < button.destination.h; ++py)
                    for (int px = 0; px < button.destination.w; ++px) {
                        int x = viewport.x + button.destination.x + px;
                        int y = viewport.y + button.destination.y + py;
                        int bx = x - viewport.x - bg.destination.x + bg.source_x;
                        int by = y - viewport.y - bg.destination.y + bg.source_y;
                        if (x < 0 || x >= M11_FB_WIDTH || y < 0 ||
                            y >= M11_FB_HEIGHT || bx < 0 || bx >= bg_w ||
                            by < 0 || by >= bg_h ||
                            x >= viewport.x + bg.destination.x + bg.destination.w ||
                            y >= viewport.y + bg.destination.y + bg.destination.h) continue;
                        uint8_t source = background[by * bg_w + bx];
                        uint8_t expected = bg_summary.metadata.bits_per_pixel == 8u
                            ? source : (source < 16u ? bg_summary.palette16[source] : 0u);
                        ++sampled;
                        if (framebuffer[y * M11_FB_WIDTH + x] == expected)
                            ++unchanged;
                    }
                dm2_v1_asset_free_pixels(background);
                if (!sampled || unchanged * 2 < sampled) {
                    fprintf(stderr, "sound dialog extra control: %d/%d unchanged\n",
                            unchanged, sampled);
                    goto done;
                }
            }
            /* Exercise every source control, including both endpoints.
             * Changing one bank must preserve the other bank's value. */
            for (unsigned bank = 0; bank < 2; ++bank) {
                for (unsigned value = 0; value < 8; ++value) {
                    uint8_t before_a, before_b;
                    if (!dm2_v1_runtime_get_sound_modes(&before_a, &before_b) ||
                        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                            loader, (uint16_t)(0x160u + bank * 0x11u + value),
                            w, h, &button) ||
                        M11_GameView_HandlePointerButton(view,
                            viewport.x + button.destination.x + button.destination.w / 2,
                            viewport.y + button.destination.y + button.destination.h / 2,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                        !dm2_v1_runtime_get_sound_modes(&a, &b) ||
                        a != (bank ? before_a : value) ||
                        b != (bank ? value : before_b)) {
                        fprintf(stderr, "sound dialog control %u/%u failed\n",
                                bank, value);
                        goto done;
                    }
                }
            }
            for (unsigned bank = 0; bank < 2; ++bank) {
                unsigned value = bank ? 2u : 3u;
                if (!dm2_v1_gdat_door_overlay_query_raw4_blit_placement(loader,
                        (uint16_t)(0x160u + bank * 0x11u + value), w, h, &button) ||
                    M11_GameView_HandlePointerButton(view,
                        viewport.x + button.destination.x + button.destination.w / 2,
                        viewport.y + button.destination.y + button.destination.h / 2,
                        DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
                    { fprintf(stderr, "sound dialog bank %u click failed\n", bank); goto done; }
                if (bank == 0u) {
                    int queued = 0, played = 0;
                    /* This restored DOS map has no registered 3/8b/6c
                     * sample. The source queue rejects the preview when
                     * that row is absent; the level change still commits. */
                    if (!dm2_v1_runtime_get_sound_option_feedback(
                            &queued, &played) || queued != -1 || played) {
                        fputs("effects confirmation queue disposition failed\n", stderr);
                        goto done;
                    }
                }
            }
            {
                DM2_V1_QueryGdatSummaryImageReceipt summary;
                DM2_V1_GdatRaw4BlitPlacement placement;
                uint8_t *selected;
                int matched = 0;
                memset(&summary, 0, sizeof(summary));
                selected = dm2_v1_asset_load_image_field(loader, 0x1a, 0x87,
                                                         3, &w, &h, &format);
                if (!selected || !dm2_v1_query_gdat_summary_image_receipt(
                        loader, 0x1a, 0x87, 3, &summary) || !summary.accepted ||
                    !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(loader,
                        0x163, w, h, &placement)) {
                    dm2_v1_asset_free_pixels(selected);
                    goto done;
                }
                M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
                for (int py = 0; py < placement.destination.h; ++py)
                    for (int px = 0; px < placement.destination.w; ++px) {
                        uint8_t source = selected[(placement.source_y + py) * w +
                                                  placement.source_x + px];
                        int dx = viewport.x + placement.destination.x + px;
                        int dy = viewport.y + placement.destination.y + py;
                        if (source < 16 && dx >= 0 && dx < M11_FB_WIDTH && dy >= 0 &&
                            dy < M11_FB_HEIGHT && framebuffer[dy * M11_FB_WIDTH + dx] ==
                                summary.palette16[source]) ++matched;
                    }
                dm2_v1_asset_free_pixels(selected);
                if (matched < 10) {
                    fprintf(stderr, "sound dialog selected image matched %d pixels colors=%u format=%d frame=%d size=%dx%d\n",
                            matched, summary.colors, format,
                            view->dm2LastRuntimeFrameAccepted, w, h);
                    goto done;
                }
            }
            if (!dm2_v1_runtime_get_sound_modes(&a, &b) ||
                dm2_v1_sound_scale_source_sfx(127u, a) != 55u ||
                dm2_v1_sound_scale_source_sfx(127u, 0u) != 0u ||
                dm2_v1_sound_scale_source_sfx(127u, 7u) != 127u) {
                fputs("sound dialog SFX gain scaling failed\n", stderr);
                goto done;
            }
            dm2_v1_sound_set_music_volume(64);
            if (dm2_v1_sound_get_music_output_volume() != 18) {
                fputs("sound dialog music output level failed\n", stderr);
                goto done;
            }
            dm2_v1_sound_set_music_volume(128);
            if (dm2_v1_sound_get_music_output_volume() != 37) {
                fputs("sound dialog host volume composition failed\n", stderr);
                goto done;
            }
            if (!dm2_v1_runtime_get_sound_modes(&a, &b) || a != 3 || b != 2 ||
                M11_GameView_HandleInput(view, M12_MENU_INPUT_BACK) !=
                    M11_GAME_INPUT_REDRAW || view->dm2DosSoundDialogActive)
                { fprintf(stderr, "sound dialog mode or close failed a=%u b=%u active=%d\n",
                          a, b, view->dm2DosSoundDialogActive); goto done; }
            if (M11_GameView_HandlePointerButton(view, sound_x, sound_y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                !view->dm2DosSoundDialogActive ||
                M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) !=
                    M11_GAME_INPUT_REDRAW || view->dm2DosSoundDialogActive) {
                fputs("sound dialog Enter did not close\n", stderr);
                goto done;
            }
        }
        M11_GameView_Shutdown(view);
    }
    puts("PASS: DM2 DOS saved option modes select normal and pressed retail CHARSHEET pixels");
    ok = 1;
done:
    if (!ok) M11_GameView_Shutdown(view);
    free(view);
    return ok;
}

static int dos_inventory_item_click_roundtrip(
    M11_GameViewState *view, DM2_V1_BootProfile *profile,
    uint8_t *framebuffer)
{
    int champion;
    uint32_t held_before;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    if (!view || !profile || !framebuffer || !loader) return 0;
    /* DOS click-slot events consume v1e0976. Opening CHARSHEET must select
     * the authenticated event hero through the source inventory-eye route. */
    if (view->inventoryPanelActive && M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW) return 0;
    if (M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW || !view->inventoryPanelActive) return 0;
    champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    if (champion < 0 || champion >= 4) {
        fputs("DM2 DOS CHARSHEET shortcut did not select source inventory owner\n",
              stderr);
        return 0;
    }
    if (!dos_inventory_name_pixels(view, profile, framebuffer, 0u)) {
        fputs("FAIL: DM2 DOS selected champion full-name raster\n", stderr);
        return 0;
    }
    held_before = dm2_v1_runtime_get_leader_hand_object();
    if (!dos_inventory_scroll_survey_check(
            view, profile, loader, framebuffer, 0u, held_before)) {
        fputs("DM2 DOS authentic DB7 scroll survey did not render source text\n",
              stderr);
        return 0;
    }
    if (!dos_inventory_bones_survey_check(
            view, profile, loader, framebuffer, held_before)) return 0;
    for (int light_hero = 0;
         light_hero < dm2_v1_runtime_get_champion_count() && light_hero < 4;
         ++light_hero) {
        int light_tested = 0;
        for (int slot = 0; slot < 30; ++slot) {
            if (!dos_inventory_item_requests_light_recalc(
                    profile, (uint8_t)light_hero, (uint8_t)slot)) continue;
            if (light_hero != champion &&
                !dos_select_inventory_eye_through_portrait(
                    view, profile, light_hero)) return 0;
            if (!view->inventoryPanelActive && M11_GameView_HandleInput(
                    view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                    M11_GAME_INPUT_REDRAW) return 0;
            if (!dos_light_inventory_item_click_roundtrip(
                    view, profile, (uint8_t)light_hero, (uint8_t)slot)) {
                fprintf(stderr,
                        "DM2 DOS authenticated light item in hero %d slot %d failed its click roundtrip\n",
                        light_hero, slot);
                return 0;
            }
            light_tested = 1;
            break;
        }
        if (light_tested) {
            if (light_hero != champion) {
                DM2_V1_DungeonInputOwner owner;
                if (view->inventoryPanelActive && M11_GameView_HandleInput(
                        view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                        M11_GAME_INPUT_REDRAW) return 0;
                if (!dm2_v1_dungeon_input_owner_init(
                        &owner, profile->graphics_md5) ||
                    !dos_click_source_event(
                        view, &owner, 7u + (unsigned)champion, 0) ||
                    dm2_v1_runtime_get_inventory_eye_champion_index() !=
                        champion || !view->inventoryPanelActive) return 0;
            }
            break;
        }
    }
    held_before = dm2_v1_runtime_get_leader_hand_object();
    /* Backpack cells avoid equipment/body-part admission. Clicking the same
     * retail cell twice restores ownership in this in-memory save session. */
    for (int slot = 13; slot < 30; ++slot) {
        uint32_t item = dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)champion, (uint8_t)slot);
        M11_GameInputResult input_result;
        int click_x, click_y;
        if (item == 0u || item == 0xffffu) continue;
        if (!dos_inventory_source_rect_unique_point(
                profile, 8 + slot, &click_x, &click_y)) continue;
        input_result = M11_GameView_HandlePointerButton(
            view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        {
            const uint32_t slot_after =
                dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)champion, (uint8_t)slot);
            const uint32_t expected_slot =
                held_before == 0u || held_before == 0xffffu
                    ? 0u : held_before;
            if (input_result != M11_GAME_INPUT_REDRAW ||
                dm2_v1_runtime_get_leader_hand_object() != item ||
                (slot_after != expected_slot &&
                 !(expected_slot == 0u && slot_after == 0xffffu))) {
                fprintf(stderr,
                        "DM2 DOS inventory click did not transfer hero %d slot %d to the source hand (input=%d held=%04x expected=%04x slot=%04x)\n",
                        champion, slot, (int)input_result,
                        (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                        (unsigned)item,
                        (unsigned)slot_after);
                return 0;
            }
        }
        if (dm2_v1_record_handle_pool((int16_t)item) == 2) {
            if (!dos_inventory_scroll_survey_check(
                    view, profile, loader, framebuffer, item, held_before)) {
                fputs("DM2 DOS held scroll did not match source text pixels\n",
                      stderr);
                return 0;
            }
        } else if (!dos_inventory_item_survey_check(
                       view, profile, loader, framebuffer, item)) {
            fputs("DM2 DOS item survey did not match source text or preserve the held record\n",
                  stderr);
            return 0;
        }
        input_result = M11_GameView_HandlePointerButton(
            view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (input_result != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)champion, (uint8_t)slot) != item) {
            fprintf(stderr,
                    "DM2 DOS inventory click did not return hero %d slot %d to its source record\n",
                    champion, slot);
            return 0;
        }
        {
            const uint32_t held_after = dm2_v1_runtime_get_leader_hand_object();
            if ((held_before == 0u || held_before == 0xffffu)
                    ? (held_after != 0u && held_after != 0xffffu)
                    : held_after != held_before) {
                fputs("DM2 DOS inventory click roundtrip changed the original hand owner\n",
                      stderr);
                return 0;
            }
        }
        if (!dos_inventory_other_hand_clicks(view, profile)) return 0;
        if (M11_GameView_HandleInput(
                view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                M11_GAME_INPUT_REDRAW || view->inventoryPanelActive) {
            fputs("DM2 DOS inventory click test could not close CHARSHEET\n",
                  stderr);
            return 0;
        }
        puts("PASS: DM2 DOS CHARSHEET click transfers and restores an authentic inventory item");
        return 1;
    }
    fputs("DM2 DOS retail save has no occupied backpack cell for click verification\n",
          stderr);
    return 0;
}

static int dos_inventory_other_hand_clicks(
    M11_GameViewState *view, DM2_V1_BootProfile *profile)
{
    int eye_champion;
    int opened_here = 0;
    unsigned int transfers = 0u;
    unsigned int selected_owner_returns = 0u;
    int portrait_switched = 0;

    if (!view || !profile) return 0;
    if (!view->inventoryPanelActive) {
        if (M11_GameView_HandleInput(
                view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                M11_GAME_INPUT_REDRAW || !view->inventoryPanelActive)
            return 0;
        opened_here = 1;
    }
    eye_champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    if (eye_champion < 0 || eye_champion >= 4) return 0;

    for (int other = 0; other < dm2_v1_runtime_get_champion_count(); ++other) {
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        int other_x = -1, other_y = -1;
        int eye_x = -1, eye_y = -1;
        if (other == eye_champion ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)other, &hero) ||
            hero.cur_hp <= 0) continue;
        const uint32_t cursor_before =
            dm2_v1_runtime_get_leader_hand_object();
        const uint32_t owner_hand_before =
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)eye_champion, 0);
        const uint32_t other_hand_before =
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)other, 0);
        for (unsigned ordinal = 0;
             ordinal < DM2_TOUCHCLICK_Compat_GetViewZoneCount(
                 DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT); ++ordinal) {
            Dm2TouchClickZonePc34Compat zone;
            if (!DM2_TOUCHCLICK_Compat_GetViewZone(
                    DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    ordinal, &zone) ||
                !(zone.buttonMask & DM1_V1_MOUSE_MASK_LEFT_PC34) ||
                zone.y != 0 || zone.h != 11) continue;
            if (zone.commandId == (unsigned)(7 + other)) {
                other_x = zone.x + zone.w / 2;
                other_y = zone.y + zone.h / 2;
            }
            if (zone.commandId == (unsigned)(7 + eye_champion)) {
                eye_x = zone.x + zone.w / 2;
                eye_y = zone.y + zone.h / 2;
            }
        }
        /* The nonselected portrait's lower header shares event 11 with
         * the selected header. It must not close CHARSHEET. */
        {
            DM2_V1_DungeonInputOwner owner;
            DM2_V1_DungeonInputReceipt route;
            if (other_x < 0 ||
                !dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) ||
                !dm2_v1_dungeon_input_owner_route_pc_view(
                    &owner, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    (int16_t)other_x, 34, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) || !route.accepted ||
                route.event_index != 11u || route.source_h != 37 ||
                M11_GameView_HandlePointerButton(view, other_x, 34,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
                !view->inventoryPanelActive ||
                dm2_v1_runtime_get_inventory_eye_champion_index() != eye_champion) {
                fputs("DM2 DOS nonselected lower portrait header accepted return\n",
                      stderr);
                return 0;
            }
        }
        if (other_x < 0 || eye_x < 0 ||
            M11_GameView_HandlePointerButton(view, other_x, other_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            !view->inventoryPanelActive ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != other ||
            M11_GameView_HandlePointerButton(view, eye_x, eye_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            !view->inventoryPanelActive ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != eye_champion ||
            dm2_v1_runtime_get_leader_hand_object() != cursor_before ||
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)eye_champion, 0) != owner_hand_before ||
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)other, 0) != other_hand_before)
            return 0;
        portrait_switched = 1;
        puts("PASS: original DOS inventory portrait switches between living heroes");
        break;
    }
    if (!portrait_switched) return 0;

    for (int source_slot = 0; source_slot < 8; ++source_slot) {
        const int champion = source_slot / 2;
        const int hand = source_slot & 1;
        const uint32_t item = dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)champion, (uint8_t)hand);
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        const int light_source = item != 0u && item != 0xffffu &&
            dos_inventory_item_requests_light_recalc(
                profile, (uint8_t)champion, (uint8_t)hand);
        int x, y;
        if (item == 0u || item == 0xffffu ||
            !dm2_v1_runtime_get_source_hero_state(
                (uint8_t)champion, &hero) || hero.cur_hp <= 0) continue;
        if (!dos_inventory_source_rect_unique_point(
                profile, source_slot, &x, &y)) continue;

        if (champion == eye_champion) {
            const uint32_t held_before =
                dm2_v1_runtime_get_leader_hand_object();
            M11_GameInputResult result = M11_GameView_HandlePointerButton(
                    view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
            if (result != M11_GAME_INPUT_REDRAW || view->inventoryPanelActive ||
                dm2_v1_runtime_get_inventory_eye_champion_index() != -1 ||
                dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)champion, (uint8_t)hand) != item ||
                dm2_v1_runtime_get_leader_hand_object() != held_before) {
                fprintf(stderr,
                        "DM2 DOS selected inventory owner %d hand did not return to viewport at %d,%d result=%d panel=%d eye=%d\n",
                        champion, x, y, result, view->inventoryPanelActive,
                        dm2_v1_runtime_get_inventory_eye_champion_index());
                return 0;
            }
            {
                DM2_V1_DungeonInputOwner owner;
                if (!dm2_v1_dungeon_input_owner_init(
                        &owner, profile->graphics_md5) ||
                    !dos_click_source_event(view, &owner,
                        7u + (unsigned)champion, 0) ||
                    !view->inventoryPanelActive ||
                    dm2_v1_runtime_get_inventory_eye_champion_index() !=
                        champion) return 0;
            }
            ++selected_owner_returns;
            continue;
        }

        {
            const uint32_t held_before =
                dm2_v1_runtime_get_leader_hand_object();
            DM2_V1_CLightM11Receipt light_before, light_after_take,
                light_after_restore;
            const int light_receipt_before = light_source &&
                dm2_v1_runtime_current_c_light_receipt(&light_before) &&
                light_before.valid;
            /* Temporarily empty only the active hand so an unrelated held
             * item cannot make the source reject this other hero's hand
             * because it does not fit that slot. Restore it after roundtrip. */
            if (held_before != 0u && held_before != 0xffffu &&
                dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0) return 0;
            /* The public fixture setter also mirrors an active action hand.
             * Restore that equipped item before exercising a cursor-only
             * source click; source clicks keep these owners distinct. */
            if (dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)champion, (uint8_t)hand) != item &&
                dm2_v1_runtime_set_champion_inventory_object(
                    (uint8_t)champion, (uint8_t)hand, item) != 0) return 0;
            M11_GameInputResult result = M11_GameView_HandlePointerButton(
                view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
            uint32_t slot_after = dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)champion, (uint8_t)hand);
            if (result != M11_GAME_INPUT_REDRAW ||
                dm2_v1_runtime_get_leader_hand_object() != item ||
                (slot_after != 0u && slot_after != 0xffffu)) {
                fprintf(stderr,
                        "DM2 DOS rect %02x failed to move hero %d hand %d item %04x at %d,%d (input=%d eye=%d held=%04x slot=%04x)\n",
                        (unsigned)(0xd1 + source_slot), champion, hand,
                        (unsigned)item, x, y, (int)result,
                        dm2_v1_runtime_get_inventory_eye_champion_index(),
                        (unsigned)dm2_v1_runtime_get_leader_hand_object(),
                        (unsigned)slot_after);
                return 0;
            }
            if (light_source &&
                (!dm2_v1_runtime_current_c_light_receipt(&light_after_take) ||
                 !light_after_take.valid ||
                 (light_receipt_before && light_before.dynamic_map &&
                  !light_after_take.dynamic_map))) {
                fputs("DM2 DOS light-source transfer did not refresh its source C_LIGHT receipt\n",
                      stderr);
                return 0;
            }
            result = M11_GameView_HandlePointerButton(
                view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
            if (result != M11_GAME_INPUT_REDRAW ||
                dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)champion, (uint8_t)hand) != item ||
                (dm2_v1_runtime_get_leader_hand_object() != 0u &&
                 dm2_v1_runtime_get_leader_hand_object() != 0xffffu)) {
                fprintf(stderr,
                        "DM2 DOS rect %02x failed to restore hero %d hand %d item %04x\n",
                        (unsigned)(0xd1 + source_slot), champion, hand,
                        (unsigned)item);
                return 0;
            }
            if (light_source) {
                if (!dm2_v1_runtime_current_c_light_receipt(&light_after_restore) ||
                    !light_after_restore.valid ||
                    (light_receipt_before && light_before.dynamic_map &&
                     (!light_after_restore.dynamic_map ||
                      light_after_restore.source_state_hash !=
                          light_before.source_state_hash))) {
                    fputs("DM2 DOS light-source roundtrip failed to restore its source C_LIGHT receipt\n",
                          stderr);
                    return 0;
                }
                ++dos_light_item_transactions;
            }
            if (held_before != 0u && held_before != 0xffffu &&
                dm2_v1_runtime_set_leader_hand_object(held_before) != 0)
                return 0;
            ++transfers;
            ++dos_other_hand_transactions;
        }
    }

    for (int champion = 0;
         champion < dm2_v1_runtime_get_champion_count() && champion < 4;
         ++champion) {
        for (int slot = 0; slot < 30; ++slot) {
            if (dos_inventory_item_requests_light_recalc(
                    profile, (uint8_t)champion, (uint8_t)slot)) {
                ++dos_light_item_candidates;
            }
        }
    }

    if (transfers > 0u)
        printf("PASS: authentic DM2 DOS hand rectangles round-trip %u other-hero items; %u selected-owner clicks return to viewport\n",
               transfers, selected_owner_returns);
    else
        printf("SKIP: this DM2 DOS save has no occupied non-owner hand rectangle (%u selected-owner clicks return to viewport)\n",
               selected_owner_returns);
    if (opened_here && M11_GameView_HandleInput(
            view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW) return 0;
    return 1;
}

static int dos_squad_hand_items_match_retail_gdat(
    DM2_V1_BootProfile *profile,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT])
{
    const DM2_V1_AssetLoader *loader =
        profile ? dm2_v1_boot_asset_loader(profile) : NULL;
    DM2_V1_InterfacePalette interface_palette;
    size_t translation_size = 0u;
    const uint8_t *translation;
    int item_icons_checked = 0;
    if (!loader || !framebuffer ||
        !dm2_v1_asset_load_interface_palette(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
            DM2_GDAT_INTERFACE_PALETTE_FIELD, &interface_palette) ||
        !interface_palette.hash) return 0;
    translation = dm2_v1_asset_load_typed_sized(
        loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW7, 1, &translation_size);
    if (!translation || translation_size < 256u) {
        fputs("DM2 hand icon RAW7/1 palette translation table is unavailable\n",
              stderr);
        return 0;
    }

    for (uint8_t champion = 0u;
         champion < (uint8_t)dm2_v1_runtime_get_champion_count() &&
         champion < 4u; ++champion) {
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        if (!dm2_v1_runtime_get_source_hero_state(champion, &hero) ||
            hero.party_position < 0 || hero.party_position > 3 ||
            hero.absolute_direction < 0 || hero.absolute_direction > 3 ||
            hero.cur_hp <= 0) continue;

        for (uint8_t hand = 0u; hand < 2u; ++hand) {
            DM2_V1_RuntimeInventoryIconSource source;
            DM2_V1_QueryGdatSummaryImageReceipt summary;
            int matched_pixels = 0;
            int opaque_pixels = 0;
            int matched_shadow_pixels = 0;
            DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
            uint8_t *pixels = NULL;
            int width = 0, height = 0;
            uint16_t object = (uint16_t)dm2_v1_runtime_get_champion_inventory_object(
                champion, hand);

            if (object == 0u || object == 0xffffu ||
                !dm2_v1_runtime_is_item_hand_activable(champion, hand) ||
                !dm2_v1_runtime_get_inventory_icon_source(
                    champion, hand, &source) || source.category == 0u ||
                !dm2_v1_query_gdat_summary_image_receipt(
                    loader, source.category, source.item_type,
                    source.image_field, &summary) || !summary.accepted ||
                summary.colors != 16u) continue;
            pixels = dm2_v1_asset_load_image_field(
                loader, source.category, source.item_type, source.image_field,
                &width, &height, &format);
            if (!pixels || width <= 0 || height <= 0 ||
                (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4)) {
                dm2_v1_asset_free_pixels(pixels);
                continue;
            }

            for (uint8_t side = 0u; side < 2u && matched_pixels < 8; ++side) {
                DM2_V1_InventoryPanelHandSlotBackdropReceipt backdrop;
                DM2_V1_GdatRaw4BlitPlacement placement;
                int item_x, item_y;
                if (!dm2_v1_inventory_panel_hand_slot_backdrop_receipt(
                        loader, hand, side, (uint8_t)hero.party_position,
                        (uint8_t)dm2_v1_runtime_get_party_dir(), &backdrop) ||
                    !backdrop.valid ||
                    !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                        loader, backdrop.expanded_rect_index,
                        backdrop.decoded_width, backdrop.decoded_height,
                        &placement) || placement.destination.x < 0 ||
                    placement.destination.y < 0 ||
                    placement.destination.x + placement.destination.w >
                        M11_FB_WIDTH || placement.destination.y +
                        placement.destination.h > M11_FB_HEIGHT) continue;
                item_x = placement.destination.x +
                    (placement.destination.w - 17) / 2;
                item_y = placement.destination.y +
                    (placement.destination.h - 17) / 2;
                for (int row = 0; row < height && row < 16; ++row) {
                    for (int column = 0; column < width && column < 16;
                         ++column) {
                        uint8_t index = pixels[(size_t)row * (size_t)width +
                                               (size_t)column];
                        int x = item_x + column;
                        int y = item_y + row;
                        if (index >= 16u || index == 0x0cu) continue;
                        ++opaque_pixels;
                        if (x < 0 || y < 0 || x >= M11_FB_WIDTH ||
                            y >= M11_FB_HEIGHT) continue;
                        if (framebuffer[(size_t)y * M11_FB_WIDTH +
                                        (size_t)x] ==
                            translation[summary.palette16[index]])
                            ++matched_pixels;
                    }
                }
                for (int row = 0; row + 1 < height && row < 15; ++row) {
                    for (int column = 0; column + 1 < width && column < 15;
                         ++column) {
                        const uint8_t silhouette = pixels[
                            (size_t)row * (size_t)width + (size_t)column];
                        const uint8_t foreground = pixels[
                            (size_t)(row + 1) * (size_t)width +
                            (size_t)(column + 1)];
                        const int shadow_x = item_x + column + 1;
                        const int shadow_y = item_y + row + 1;
                        if (silhouette == 0x0cu || foreground != 0x0cu ||
                            shadow_x < 0 || shadow_y < 0 ||
                            shadow_x >= M11_FB_WIDTH ||
                            shadow_y >= M11_FB_HEIGHT) continue;
                        if (framebuffer[(size_t)shadow_y * M11_FB_WIDTH +
                                        (size_t)shadow_x] ==
                            interface_palette.palette16[0]) {
                            ++matched_shadow_pixels;
                        }
                    }
                }
            }
            dm2_v1_asset_free_pixels(pixels);
            if (opaque_pixels == 0 || matched_pixels < 8 ||
                matched_shadow_pixels == 0) {
                fprintf(stderr,
                        "DM2 squad hand item mismatch at champion %u hand %u (icon=%d/%d shadow=%d)\n",
                        (unsigned)champion, (unsigned)hand, matched_pixels,
                        opaque_pixels, matched_shadow_pixels);
                return 0;
            }
            ++item_icons_checked;
        }
    }
    if (item_icons_checked == 0) {
        fputs("DM2 DOS save has no live hand item to verify in the squad panel\n",
              stderr);
        return 0;
    }
    printf("PASS: DM2 DOS squad hand panels show %d source-mapped item icons\n",
           item_icons_checked);
    return 1;
}

static int dos_new_game_empty_hands_match_retail_gdat(
    DM2_V1_BootProfile *profile,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT])
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int checked = 0;
    if (!loader || !framebuffer ||
        !dm2_v1_runtime_get_source_hero_state(0u, &hero) ||
        hero.party_position < 0 || hero.party_position > 3) return 0;
    for (uint8_t hand = 0u; hand < 2u; ++hand) {
        DM2_V1_InventoryPanelHandSlotBackdropReceipt backdrop;
        DM2_V1_GdatRaw4BlitPlacement placement;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette16[16];
        uint32_t palette_hash = 0u;
        uint8_t *pixels;
        int width = 0, height = 0, matched = 0, opaque = 0;
        int item_x, item_y;
        if (dm2_v1_runtime_get_champion_inventory_object(0u, hand) != 0u ||
            !dm2_v1_runtime_is_item_hand_activable(0u, hand) ||
            !dm2_v1_inventory_panel_hand_slot_backdrop_receipt(
                loader, hand, 0u, (uint8_t)hero.party_position,
                (uint8_t)dm2_v1_runtime_get_party_dir(), &backdrop) ||
            !backdrop.valid ||
            !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                loader, backdrop.expanded_rect_index,
                backdrop.decoded_width, backdrop.decoded_height,
                &placement) ||
            !dm2_v1_asset_load_image_local_palette(
                loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2u,
                (uint8_t)(7u + hand), palette16, &palette_hash) ||
            palette_hash == 0u) return 0;
        pixels = dm2_v1_asset_load_image_field(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2u,
            (uint8_t)(7u + hand), &width, &height, &format);
        if (!pixels || width != 16 || height != 16 ||
            (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4)) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        item_x = placement.destination.x + (placement.destination.w - 17) / 2;
        item_y = placement.destination.y + (placement.destination.h - 17) / 2;
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                const uint8_t index = pixels[y * 16 + x];
                const int screen_x = item_x + x;
                const int screen_y = item_y + y;
                if (index >= 16u || index == 12u) continue;
                ++opaque;
                if (screen_x >= 0 && screen_x < M11_FB_WIDTH &&
                    screen_y >= 0 && screen_y < M11_FB_HEIGHT &&
                    framebuffer[(size_t)screen_y * M11_FB_WIDTH +
                                (size_t)screen_x] == palette16[index])
                    ++matched;
            }
        }
        dm2_v1_asset_free_pixels(pixels);
        if (opaque == 0 || matched != opaque) {
            fprintf(stderr,
                    "DM2 New Game empty hand %u icon mismatch (%d/%d pixels)\n",
                    (unsigned)hand, matched, opaque);
            return 0;
        }
        printf("PASS: DM2 DOS New Game empty hand %u matches %d/%d source pixels\n",
               (unsigned)hand, matched, opaque);
        ++checked;
    }
    printf("PASS: DM2 DOS New Game shows %d activable empty-hand GDAT icons\n",
           checked);
    return checked == 2;
}

static int dos_squad_backdrop_matches_source(
    DM2_V1_BootProfile *profile, int map_index,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT])
{
    const DM2_V1_AssetLoader *loader = profile
        ? dm2_v1_boot_asset_loader(profile) : NULL;
    const DM2_V1_DungeonData *dungeon = profile
        ? (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_BootExpandedRectReceipt rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *pixels;
    int width = 0, height = 0, style;
    int opaque = 0, matched = 0;
    if (!loader || !dungeon || !framebuffer ||
        (style = dm2_v1_dungeon_get_map_graphics_style(
            dungeon, map_index)) < 0 ||
        !dm2_v1_query_gdat_summary_image_receipt(
            loader, DM2_GDAT_CATEGORY_GRAPHICSSET, style, 0xf5,
            &summary) || !summary.accepted || summary.colors != 16u ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 47u, &rect) ||
        !rect.valid || rect.rect.x != 506 || rect.rect.y != 124 ||
        rect.rect.w != 43 || rect.rect.h != 43) return 0;
    pixels = dm2_v1_asset_load_image_field(loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, style, 0xf5,
        &width, &height, &format);
    if (!pixels || width != 43 || height != 43 ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_IMG9)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            uint8_t pixel = pixels[y * width + x];
            uint8_t expected = pixel < 16u
                ? summary.palette16[pixel] : pixel;
            if (expected == 0u) continue;
            ++opaque;
            if (framebuffer[(rect.rect.y / 2 + y) * M11_FB_WIDTH +
                            rect.rect.x / 2 + x] == expected)
                ++matched;
        }
    dm2_v1_asset_free_pixels(pixels);
    printf("DM2 DOS F5 style %d source pixels %d matched %d\n",
           style, opaque, matched);
    return opaque > 1000 && matched == opaque;
}

/* SKWINDOS/dm2bya.cpp:2494-2505 selects a 4x4 aura sheet,
 * with direction in X and game tick in Y. Check the original DOS
 * materials and clipped placement without extracting game data. */
static int dos_squad_aura_assets_match_source(DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *loader = profile
        ? dm2_v1_boot_asset_loader(profile) : NULL;
    static const int expected[4][4] = {
        {232, 62, 0, 0}, {296, 62, 0, 0},
        {296, 86, 0, 2}, {232, 86, 0, 2}
    };
    if (!loader) return 0;
    for (int relative = 0; relative < 4; ++relative) {
        DM2_V1_InterfaceRect rect;
        int16_t sx = 0, sy = 0;
        if (!dm2_v1_boot_query_blit_rect_details(profile,
                (uint16_t)(0x53 + relative), 21, 21, &rect, &sx, &sy) ||
            rect.x != expected[relative][0] ||
            rect.y != expected[relative][1] ||
            rect.w != 21 || rect.h != 19 ||
            sx != expected[relative][2] || sy != expected[relative][3])
            return 0;
    }
    for (int field = 0; field < 7; ++field) {
        DM2_V1_GdatImageMetadata metadata;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette[16], *pixels;
        uint32_t hash = 0u;
        int width = 0, height = 0;
        if (!dm2_v1_asset_load_image_metadata(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, field, &metadata) ||
            metadata.bits_per_pixel != 4u ||
            !dm2_v1_asset_load_image_local_palette(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, field, palette, &hash) ||
            !hash) return 0;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, field,
            &width, &height, &format);
        int valid = pixels && width == 84 && height == 84 &&
            (format == DM2_IMG_FMT_IMG3 || format == DM2_IMG_FMT_IMG9);
        dm2_v1_asset_free_pixels(pixels);
        if (!valid) return 0;
    }
    return 1;
}

static int dos_squad_figures_match_source(
    DM2_V1_BootProfile *profile,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT])
{
    const DM2_V1_AssetLoader *loader = profile
        ? dm2_v1_boot_asset_loader(profile) : NULL;
    DM2_V1_HudPartyState party;
    int total = 0, matched = 0;
    if (!loader || !framebuffer ||
        !dm2_v1_runtime_last_hud_party_state(&party) ||
        !party.dos_squad_route_valid ||
        !party.dos_invisibility_source_bound) return 0;
    for (int slot = 0; slot < party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &party.champions[slot];
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        DM2_V1_InterfaceRect rect;
        uint8_t palette[16];
        uint32_t palette_hash = 0u;
        uint8_t *pixels;
        int width = 0, height = 0, relative, direction, frame;
        if (!hero->occupied || !hero->current_hp_source_bound ||
            hero->current_hp <= 0) continue;
        if (!hero->dos_party_position_source_bound ||
            !hero->dos_absdir_source_bound) return 0;
        relative = (hero->dos_party_position + 4 -
            party.dos_party_direction) & 3;
        direction = (hero->dos_absdir + 4 -
            party.dos_party_direction) & 3;
        frame = direction + (party.dos_invisibility ? 4 : 0);
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                (uint16_t)(0x53u + relative), 17, 17, &rect) ||
            rect.w != 17 || rect.h != 17 ||
            !dm2_v1_asset_load_image_local_palette(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, slot,
                palette, &palette_hash) || !palette_hash) return 0;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, slot,
            &width, &height, &format);
        if (!pixels || width != 136 || height != 17 ||
            (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_IMG9)) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        for (int y = 0; y < 17; ++y)
            for (int x = 0; x < 17; ++x) {
                uint8_t pixel = pixels[y * 136 + frame * 17 + x];
                uint8_t expected;
                if (pixel == 12u) continue;
                expected = pixel < 16u ? palette[pixel] : pixel;
                ++total;
                if (framebuffer[(rect.y + y) * M11_FB_WIDTH + rect.x + x] ==
                    expected) ++matched;
            }
        dm2_v1_asset_free_pixels(pixels);
    }
    printf("DM2 DOS squad figures source pixels %d matched %d\n",
           total, matched);
    return total > 100 && matched == total;
}

static int dos_squad_icons_match_source(
    DM2_V1_BootProfile *profile,
    const uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT])
{
    const DM2_V1_AssetLoader *loader = profile
        ? dm2_v1_boot_asset_loader(profile) : NULL;
    DM2_V1_HudPartyState party;
    int total[2] = {0, 0}, matched[2] = {0, 0};
    if (!loader || !framebuffer ||
        !dm2_v1_runtime_last_hud_party_state(&party) ||
        !party.dos_squad_route_valid ||
        !party.dos_spell_selection_source_bound ||
        !party.dos_sleeping_source_bound || party.dos_sleeping) return 0;
    for (int slot = 0; slot < party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &party.champions[slot];
        int relative, mirror;
        if (!hero->occupied || !hero->current_hp_source_bound ||
            hero->current_hp <= 0) continue;
        if (!hero->dos_party_position_source_bound ||
            !hero->dos_spell_cooldown_source_bound ||
            hero->dos_spell_cooldown) continue;
        relative = (hero->dos_party_position + 4 -
            party.dos_party_direction) & 3;
        mirror = relative == 1 || relative == 2;
        for (int kind = 0; kind < 2; ++kind) {
            DM2_V1_InterfaceRect rect;
            DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
            uint8_t palette[16];
            uint32_t palette_hash = 0u;
            uint8_t *pixels;
            int width = 0, height = 0;
            int field = kind == 0
                ? (relative <= 1 ? 6 : 8) +
                    (party.dos_spell_selected_hero_index == slot)
                : (relative <= 1 ? 10 : 12) +
                    (party.leader_index == slot);
            if (!dm2_v1_asset_load_image_local_palette(loader,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field,
                    palette, &palette_hash) || !palette_hash) return 0;
            pixels = dm2_v1_asset_load_image_field(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field,
                &width, &height, &format);
            if (!pixels || format != DM2_IMG_FMT_IMG3 ||
                width != (kind == 0 ? 18 : 19) ||
                height != (kind == 0 ? 13 : 19) ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                    (uint16_t)((kind == 0 ? 0x57 : 0x53) + relative),
                    width, height, &rect)) {
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x) {
                    int exclusive = kind == 0
                        ? (mirror ? x >= width - 5 : x < 5)
                        : (mirror ? x >= width - 2 : x < 2);
                    uint8_t pixel, expected;
                    if (!exclusive) continue;
                    pixel = pixels[y * width + (mirror ? width - 1 - x : x)];
                    if (pixel == 4u) continue;
                    expected = pixel < 16u ? palette[pixel] : pixel;
                    ++total[kind];
                    if (framebuffer[(rect.y + y) * M11_FB_WIDTH +
                                    rect.x + x] == expected)
                        ++matched[kind];
                }
            dm2_v1_asset_free_pixels(pixels);
        }
    }
    printf("DM2 DOS squad icon source pixels spell %d/%d leader %d/%d\n",
           matched[0], total[0], matched[1], total[1]);
    return total[0] > 10 && total[1] >= 3 &&
        matched[0] == total[0] && matched[1] == total[1];
}

static int nonpc_title_resume_rejects_dos_saves(
    const char *platform_archive,
    const char *dos_archive,
    DM2_Platform expected_platform,
    const char *platform_name)
{
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_BootProfile *profile;
    DM2_V1_StartupMenuPointerLayout layout;
    DM2_V1_StartupExecution execution;
    DM2_V1_StartupHostActionReceipt action_receipt;
    DM2_SKSaveCorpusReceipt corpus;
    uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
    char dos_save_root[1024];
    unsigned int tick;
    int result;

    if (!file_readable(platform_archive) || !file_readable(dos_archive)) {
        printf("SKIP: %s title Resume / DOS-save boundary media is not set\n",
               platform_name);
        return 1;
    }
    if (snprintf(dos_save_root, sizeof(dos_save_root), "%s::data",
                 dos_archive) < 0 ||
        !dm2_v1_sksave_corpus_scan_ordered(dos_save_root, 0, &corpus) ||
        corpus.valid_slot_mask == 0u) {
        fprintf(stderr,
                "FAIL: no authentic DOS SKSAVE<n>.DAT slot was admitted for the %s policy test\n",
                platform_name);
        return 0;
    }

    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = platform_archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) {
        fprintf(stderr, "FAIL: authentic DM2 %s archive did not enter M11\n",
                platform_name);
        return 0;
    }
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (profile->platform != expected_platform) {
        fprintf(stderr,
                "FAIL: DM2 %s test archive resolved to platform %d, expected %d\n",
                platform_name, (int)profile->platform, (int)expected_platform);
        M11_GameView_Shutdown(&view);
        return 0;
    }
    M11_GameView_SetBootProbeMode(&view, 1);
    for (tick = 0u; tick < 20000u &&
                    !view.dm2State.startup_menu_active &&
                    !view.dm2FmtownsTitleRejected; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&layout, 0, sizeof(layout));
    if (!view.dm2State.startup_menu_active || view.dm2State.level_loaded ||
        !dm2_v1_boot_startup_menu_pointer_layout(profile, &layout) ||
        !layout.valid || layout.resume_game.w <= 0 ||
        layout.resume_game.h <= 0) {
        fprintf(stderr,
                "FAIL: authentic DM2 %s did not reach a source Resume hitbox\n",
                platform_name);
        M11_GameView_Shutdown(&view);
        return 0;
    }

    /* A real DOS save is deliberately made visible to this non-DOS profile.
     * The selected game's title menu must not pass that file to the DOS
     * SKSAVE loader. */
    dm2_v1_boot_set_save_root(profile, dos_save_root);
    snprintf(view.dm2State.startup_save_root,
             sizeof(view.dm2State.startup_save_root), "%s", dos_save_root);
    view.dm2State.startup_resume_available = 1;
    view.dm2State.startup_slot_mask = corpus.valid_slot_mask;
    memset(&execution, 0, sizeof(execution));
    memset(&action_receipt, 0, sizeof(action_receipt));
    if (dm2_v1_boot_startup_execute_original_pointer_from_runtime_state(
            profile, 1, dos_save_root, 1, corpus.valid_slot_mask, 0,
            layout.resume_game.x + layout.resume_game.w / 2,
            layout.resume_game.y + layout.resume_game.h / 2,
            NULL, NULL, &execution, &action_receipt)) {
        fprintf(stderr,
                "FAIL: DM2 %s boot Resume route admitted DOS SKSAVE data\n",
                platform_name);
        M11_GameView_Shutdown(&view);
        return 0;
    }
    result = M11_GameView_HandlePointerButton(
        &view,
        layout.resume_game.x + layout.resume_game.w / 2,
        layout.resume_game.y + layout.resume_game.h / 2,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (result != M11_GAME_INPUT_IGNORED ||
        view.dm2StartupSaveSelectActive ||
        M11_GameView_IsDialogOverlayActive(&view) ||
        !view.dm2State.startup_menu_active || view.dm2State.level_loaded) {
        fprintf(stderr,
                "FAIL: DM2 %s title Resume consumed an authentic DOS SKSAVE slot (result=%d chooser=%d dialog=%d menu=%d level=%d)\n",
                platform_name, result, view.dm2StartupSaveSelectActive,
                M11_GameView_IsDialogOverlayActive(&view),
                view.dm2State.startup_menu_active,
                view.dm2State.level_loaded);
        M11_GameView_Shutdown(&view);
        return 0;
    }
    M11_GameView_Shutdown(&view);
    printf("PASS: authentic DM2 %s title Resume does not consume DOS SKSAVE data\n",
           platform_name);
    return 1;
}

/* The retail English and French DOS executables contain the same title
 * keyboard table (SKULLWIN/v1d39bc.dat). Enter sends event 0xd7 even
 * when a host save row happens to be selected. */
static int dos_french_title_enter(const char *archive)
{
    static M11_GameViewState view;
    M11_GameLaunchSpec spec;
    static uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
    int ok;

    if (!file_readable(archive)) {
        puts("SKIP: authentic DM2 French DOS archive is not staged");
        return 1;
    }
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) return 0;
    view.bootProbeFastForward = 1;
    for (int i = 0; i < 1000 && view.dm2DosMveIntroActive &&
                        !view.dm2DosMveIntroRejected; ++i)
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    ok = view.dm2BootProfile &&
        ((DM2_V1_BootProfile *)view.dm2BootProfile)->platform ==
            DM2_PLATFORM_PC_FR &&
        ((DM2_V1_BootProfile *)view.dm2BootProfile)->dos_startup_media_verified &&
        ((DM2_V1_BootProfile *)view.dm2BootProfile)->dos_startup_media.french_dos &&
        view.dm2DosMveIntroComplete && !view.dm2DosMveIntroActive &&
        !view.dm2DosMveIntroRejected &&
        view.dm2State.startup_menu_active;
    if (ok) {
        M11_GameInputResult result;
        view.dm2State.startup_resume_available = 1;
        view.dm2State.startup_menu_selected_row = 0;
        result = M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT);
        ok = result == M11_GAME_INPUT_REDRAW &&
            !view.dm2StartupSaveSelectActive &&
            !view.dm2State.startup_menu_active &&
            view.dm2State.level_loaded;
        if (ok) {
            DM2_V1_DungeonInputOwner owner;
            DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
            ok = view.dm2LastRuntimeFrameAccepted &&
                view.dm2LastRuntimeRealAssetsReady &&
                view.dm2LastRuntimeNoCoreFallbacks &&
                view.dm2LastRuntimeFallbackDrawCount == 0 &&
                dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5) &&
                dos_new_game_spell_input(&view, &owner);
            if (!ok) fputs("FAIL: French DOS new-game frame or spell input\n", stderr);
            if (ok) {
                ok = M11_GameView_HandleInput(
                         &view, M12_MENU_INPUT_INVENTORY_TOGGLE) ==
                         M11_GAME_INPUT_REDRAW && view.inventoryPanelActive &&
                     dm2_v1_runtime_get_inventory_eye_champion_index() >= 0;
                if (ok) {
                    memset(framebuffer, 0, sizeof(framebuffer));
                    M11_GameView_Draw(&view, framebuffer,
                                      M11_FB_WIDTH, M11_FB_HEIGHT);
                    ok = dos_inventory_icons_match_retail_gdat(
                        profile, framebuffer, 0);
                }
                if (!ok) fputs("FAIL: French DOS CHARSHEET RAW4 icons or palette differ from retail GDAT\n",
                               stderr);
            }
        }
        if (!ok) fprintf(stderr, "French Enter result=%d menu=%d loaded=%d save=%d\n",
                        result, view.dm2State.startup_menu_active,
                        view.dm2State.level_loaded, view.dm2StartupSaveSelectActive);
    } else {
        if (view.dm2BootProfile) {
            const DM2_V1_DosStartupMediaReceipt *r =
                &((DM2_V1_BootProfile *)view.dm2BootProfile)->dos_startup_media;
            fprintf(stderr, "French receipt valid%d complete%d batch%d iop%d splash%d ftl%d "
                "intro%d end%d pcx%d mve%d/%d offsets%u/%u\n", r->valid, r->complete,
                r->batch_dispatches_ibmiop, r->ibmiop_verified, r->splash_verified,
                r->ftl_verified, r->intro_verified, r->end_verified,
                r->intrplay_pcx_verified, r->intro_has_interplay_mve,
                r->end_has_interplay_mve, r->intro_mve_header_offset, r->end_mve_header_offset);
        }
        fprintf(stderr, "French boot profile=%d intro=%d active=%d rejected=%d menu=%d\n",
                view.dm2BootProfile ? (int)((DM2_V1_BootProfile *)view.dm2BootProfile)->platform : -1,
                view.dm2DosMveIntroComplete, view.dm2DosMveIntroActive, view.dm2DosMveIntroRejected,
                view.dm2State.startup_menu_active);
    }
    M11_GameView_Shutdown(&view);
    puts(ok ? "PASS: French DOS title Enter dispatches NEW GAME" :
              "FAIL: French DOS title Enter did not dispatch NEW GAME");
    return ok;
}

/* Probe slots omitted by the existing slot-0/slot-3 presentation checks.
 * This keeps all four retail save members in the food-candidate search while
 * leaving the archive and extracted save files read-only. */
static int dos_resume_slot_food_probe(const char *archive, int slot)
{
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_SKSaveCorpusReceipt corpus;
    DM2_V1_StartupMenuPointerLayout layout;
    DM2_V1_DialogueOpenPanelHostCommand save_panel;
    DM2_V1_BootProfile *profile;
    uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
    char save_root[1024];
    int ok = 0;

    if (!archive || slot < 1 || slot > 2 || !file_readable(archive))
        return 0;
    if (snprintf(save_root, sizeof(save_root), "%s::data", archive) < 0 ||
        !dm2_v1_sksave_corpus_scan_ordered(save_root, 0, &corpus) ||
        !(corpus.valid_slot_mask & (1u << slot)))
        return 0;

    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        M11_GameView_Shutdown(&view);
        return 0;
    }
    view.bootProbeFastForward = 1;
    for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    memset(&layout, 0, sizeof(layout));
    memset(&save_panel, 0, sizeof(save_panel));
    if (!profile || !view.dm2State.startup_menu_active ||
        !dm2_v1_boot_startup_menu_pointer_layout(profile, &layout) ||
        !layout.valid ||
        !dm2_v1_boot_dialogue_open_panel_host_command(profile, &save_panel))
        goto done;
    dm2_v1_boot_set_save_root(profile, save_root);
    snprintf(view.dm2State.startup_save_root,
             sizeof(view.dm2State.startup_save_root), "%s", save_root);
    view.dm2State.startup_slot_mask = corpus.valid_slot_mask;
    if (M11_GameView_HandlePointerButton(
            &view,
            layout.resume_game.x + layout.resume_game.w / 2,
            layout.resume_game.y + layout.resume_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.dm2StartupSaveSelectActive)
        goto done;
    for (int i = 0; i < slot; ++i) {
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW)
            goto done;
    }
    if (M11_GameView_HandlePointerButton(
            &view, save_panel.save_list_rect.x + 1,
            save_panel.save_list_rect.y + 4 + 7 * slot,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view.dm2StartupSaveSelectSelectedRow != slot ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_REDRAW || view.dm2StartupSaveSelectActive ||
        !view.dm2State.level_loaded ||
        view.dm2DosLastSaveSlotPlusOne != slot + 1)
        goto done;
    printf("PASS: authentic DM2 DOS SKSAVE%d enters the live runtime\n", slot);
    ok = dos_resume_food_consume_input(&view, profile);

done:
    if (!ok && view.dm2BootProfile)
        fprintf(stderr, "FAIL: DM2 DOS SKSAVE%d food-candidate probe\n", slot);
    M11_GameView_Shutdown(&view);
    return ok;
}

/* Exercise the public mouse-down/up lifecycle against the original DOS
 * CHARSHEET eye images. This checks only the eye control, not the survey. */
static int dos_inventory_eye_hold_check(
    M11_GameViewState *view, const DM2_V1_BootProfile *profile,
    const DM2_V1_AssetLoader *loader, uint8_t *framebuffer,
    uint8_t *overlay_mask)
{
    DM2_V1_GdatRaw4BlitPlacement placement;
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_InterfaceRect viewport;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int width = 0, height = 0, ok = 1;
    uint8_t *pixels = dm2_v1_asset_load_image_field(
        loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x21,
        &width, &height, &format);
    if (!pixels || !overlay_mask ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    memset(&summary, 0, sizeof(summary));
    memset(&placement, 0, sizeof(placement));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x21, &summary) ||
        !summary.accepted || summary.colors != 16u ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x222, width, height, &placement) ||
        placement.source_x < 0 || placement.source_y < 0 ||
        placement.source_x + placement.destination.w > width ||
        placement.source_y + placement.destination.h > height ||
        placement.destination.x < 0 || placement.destination.y < 0 ||
        placement.destination.w <= 0 || placement.destination.h <= 0 ||
        placement.destination.x + placement.destination.w > M11_FB_WIDTH ||
        placement.destination.y + placement.destination.h > M11_FB_HEIGHT) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    /* DOS inventory graphics and hit rectangles are viewport-local. */
    placement.destination.x += viewport.x;
    placement.destination.y += viewport.y;
    int x = placement.destination.x + 1;
    int y = placement.destination.y + 1;
    int selected = dm2_v1_runtime_get_inventory_eye_champion_index();
    M11_GameInputResult press = M11_GameView_HandlePointerButton(
        view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (press != M11_GAME_INPUT_REDRAW ||
        !view->dm2State.inventoryEyeHeld ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != selected) {
        fprintf(stderr, "DM2 eye press: result=%d held=%d hero=%d expected=%d\n",
                press, view->dm2State.inventoryEyeHeld,
                dm2_v1_runtime_get_inventory_eye_champion_index(), selected);
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (dm2_v1_runtime_get_leader_hand_object() == 0u ||
        dm2_v1_runtime_get_leader_hand_object() == 0xffffu) {
        const uint8_t *font = NULL;
        uint32_t font_hash = 0u;
        DM2_V1_InterfacePalette palette;
        DM2_V1_GdatNameReceipt strength;
        DM2_V1_GdatRaw4BlitPlacement labels, values;
        int checked = 0, mismatches = 0;
        if (!dm2_v1_boot_interface_font_table((DM2_V1_BootProfile *)profile,
                &font, &font_hash) || !font || !font_hash ||
            !dm2_v1_boot_interface_palette((DM2_V1_BootProfile *)profile,
                &palette) ||
            !dm2_v1_query_cmdstr_name_receipt(loader, 7, 0, 0x21, &strength) ||
            !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                loader, 0x22d, 1, 1, &labels) ||
            !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                loader, 0x22f, 1, 1, &values)) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        labels.destination.x += viewport.x;
        labels.destination.y += viewport.y;
        values.destination.x += viewport.x;
        values.destination.y += viewport.y;
        {
            DM2_V1_QueryGdatSummaryImageReceipt art;
            DM2_V1_GdatRaw4BlitPlacement art_placement;
            DM2_ImageFormat art_format = DM2_IMG_FMT_UNKNOWN;
            uint8_t *art_pixels = NULL;
            int art_width = 0, art_height = 0, art_checked = 0;
            memset(&art, 0, sizeof(art));
            memset(&art_placement, 0, sizeof(art_placement));
            if (!dm2_v1_query_gdat_summary_image_receipt(
                    loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 1,
                    &art) || !art.accepted || art.colors != 16u ||
                !(art_pixels = dm2_v1_asset_load_image_field(
                    loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 1,
                    &art_width, &art_height, &art_format)) ||
                art_width <= 0 || art_height <= 0 ||
                !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                    loader, 0x01eeu, art_width, art_height,
                    &art_placement) ||
                art_placement.destination.x < 0 ||
                art_placement.destination.y < 0 ||
                art_placement.destination.w <= 0 ||
                art_placement.destination.h <= 0 ||
                art_placement.destination.x + art_placement.destination.w >
                    M11_FB_WIDTH ||
                art_placement.destination.y + art_placement.destination.h >
                    M11_FB_HEIGHT) {
                fprintf(stderr,
                    "DM2 skill art unavailable: accepted=%u colors=%u dims=%dx%d format=%d rect=%d,%d %dx%d\n",
                    art.accepted, art.colors, art_width, art_height,
                    art_format, art_placement.destination.x,
                    art_placement.destination.y, art_placement.destination.w,
                    art_placement.destination.h);
                dm2_v1_asset_free_pixels(art_pixels);
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
            art_placement.destination.x += viewport.x;
            art_placement.destination.y += viewport.y;
            for (int row = 0; row < art_placement.destination.h; ++row) {
                for (int col = 0; col < art_placement.destination.w; ++col) {
                    const int xpix = art_placement.destination.x + col;
                    const int ypix = art_placement.destination.y + row;
                    const size_t offset = (size_t)ypix * M11_FB_WIDTH +
                                          (size_t)xpix;
                    const uint8_t index = art_pixels[
                        (size_t)(art_placement.source_y + row) *
                            (size_t)art_width +
                        (size_t)(art_placement.source_x + col)];
                    int text_pixel = 0;
                    for (int line = 0; line < 10; ++line) {
                        const int label_baseline =
                            labels.destination.y + line * 7;
                        if (xpix >= labels.destination.x &&
                            xpix < labels.destination.x + 160 &&
                            ypix >= label_baseline - 4 &&
                            ypix < label_baseline + 2)
                            text_pixel = 1;
                        if (line >= 4) {
                            const int value_baseline = values.destination.y +
                                (line - 4) * 7;
                            if (xpix >= values.destination.x &&
                                xpix < values.destination.x + 48 &&
                                ypix >= value_baseline - 4 &&
                                ypix < value_baseline + 2)
                                text_pixel = 1;
                        }
                    }
                    const int eye_pixel =
                        xpix >= placement.destination.x &&
                        xpix < placement.destination.x + placement.destination.w &&
                        ypix >= placement.destination.y &&
                        ypix < placement.destination.y + placement.destination.h;
                    overlay_mask[offset] = 1u;
                    if (text_pixel || eye_pixel) continue;
                    if ((art.metadata.bits_per_pixel == 4u && index >= 16u) ||
                        framebuffer[offset] !=
                            (art.metadata.bits_per_pixel == 8u
                                 ? index : art.palette16[index])) {
                        fprintf(stderr,
                            "DM2 DOS skill-panel artwork mismatch at %d,%d\n",
                            xpix, ypix);
                        dm2_v1_asset_free_pixels(art_pixels);
                        dm2_v1_asset_free_pixels(pixels);
                        return 0;
                    }
                    ++art_checked;
                }
            }
            dm2_v1_asset_free_pixels(art_pixels);
            if (art_checked == 0) {
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
            puts("PASS: DM2 DOS empty-hand skill panel draws original CHARSHEET art");
        }
        {
            DM2_V1_RuntimeInventorySkillPanel skill_panel;
            static const uint8_t skill_text[15] = {
                4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18
            };
            if (!dm2_v1_runtime_get_inventory_skill_panel(&skill_panel)) {
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
            for (int skill = 0; skill < 4; ++skill) {
                DM2_V1_GdatNameReceipt name;
                char expanded[DM2_V1_CMDSTR_TEXT_CAP * 2u];
                int level = skill_panel.major_skill_level[skill];
                if (level <= 1) continue;
                if (level > 16) level = 16;
                if (!dm2_v1_query_cmdstr_name_receipt(
                        loader, 7, 0, skill_text[level - 2], &name)) continue;
                char *token = strchr(name.text, 1);
                if (token && token[1] == '1') {
                    DM2_V1_GdatNameReceipt class_name;
                    if (!dm2_v1_query_cmdstr_name_receipt(
                            loader, 7, 0, skill, &class_name)) continue;
                    *token = '\0';
                    snprintf(expanded, sizeof(expanded), "%s%s%s", name.text,
                             class_name.text, token + 2);
                } else {
                    snprintf(expanded, sizeof(expanded), "%s", name.text);
                }
                for (size_t i = 0; expanded[i]; ++i) {
                    unsigned ch = (unsigned char)expanded[i];
                    if (ch >= 128u) continue;
                    for (int row = 0; row < 5; ++row)
                        for (int col = 0; col < 5; ++col) {
                            int px = labels.destination.x + (int)i * 6 + col;
                            int py = labels.destination.y + skill * 7 - 4 + row;
                            if ((font[row * 128 + ch] & (0x10u >> col)) &&
                                px >= 0 && px < M11_FB_WIDTH && py >= 0 &&
                                py < M11_FB_HEIGHT)
                                overlay_mask[(size_t)py * M11_FB_WIDTH +
                                             (size_t)px] = 1u;
                        }
                }
            }
            for (int ability = 1; ability <= 6; ++ability) {
                DM2_V1_GdatNameReceipt name;
                DM2_V1_SkprojectFmtNumReceipt current, maximum;
                char max_text[6] = "/";
                const int baseline = values.destination.y + (ability - 1) * 7;
                if (dm2_v1_query_cmdstr_name_receipt(
                        loader, 7, 0, 0x20 + ability, &name)) {
                    for (size_t i = 0; name.text[i]; ++i) {
                        unsigned ch = (unsigned char)name.text[i];
                        if (ch >= 128u) continue;
                        for (int row = 0; row < 5; ++row)
                            for (int col = 0; col < 5; ++col) {
                                int px = labels.destination.x + (int)i * 6 + col;
                                int py = baseline - 4 + row;
                                if ((font[row * 128 + ch] & (0x10u >> col)) &&
                                    px >= 0 && px < M11_FB_WIDTH && py >= 0 &&
                                    py < M11_FB_HEIGHT)
                                    overlay_mask[(size_t)py * M11_FB_WIDTH +
                                                 (size_t)px] = 1u;
                            }
                    }
                }
                if (dm2_v1_skproject_fmt_num(
                        (uint16_t)skill_panel.current[ability], 1, 3,
                        &current) &&
                    dm2_v1_skproject_fmt_num(
                        (uint16_t)skill_panel.maximum[ability], 1, 3,
                        &maximum)) {
                    memcpy(max_text + 1, maximum.returned_text, 4);
                    for (size_t i = 0; current.returned_text[i]; ++i) {
                        unsigned ch = (unsigned char)current.returned_text[i];
                        if (ch >= 128u) continue;
                        for (int row = 0; row < 5; ++row)
                            for (int col = 0; col < 5; ++col) {
                                int px = values.destination.x + (int)i * 6 + col;
                                int py = baseline - 4 + row;
                                if ((font[row * 128 + ch] & (0x10u >> col)) &&
                                    px >= 0 && px < M11_FB_WIDTH && py >= 0 &&
                                    py < M11_FB_HEIGHT)
                                    overlay_mask[(size_t)py * M11_FB_WIDTH +
                                                 (size_t)px] = 1u;
                            }
                    }
                    for (size_t i = 0; max_text[i]; ++i) {
                        unsigned ch = (unsigned char)max_text[i];
                        if (ch >= 128u) continue;
                        for (int row = 0; row < 5; ++row)
                            for (int col = 0; col < 5; ++col) {
                                int px = values.destination.x + 18 +
                                         (int)i * 6 + col;
                                int py = baseline - 4 + row;
                                if ((font[row * 128 + ch] & (0x10u >> col)) &&
                                    px >= 0 && px < M11_FB_WIDTH && py >= 0 &&
                                    py < M11_FB_HEIGHT)
                                    overlay_mask[(size_t)py * M11_FB_WIDTH +
                                                 (size_t)px] = 1u;
                            }
                    }
                }
            }
        }
        /* Compare foreground pixels of the first ability label at its
         * source baseline. The skill rows may vary with the selected hero. */
        for (size_t i = 0; strength.text[i]; ++i) {
            unsigned ch = (unsigned char)strength.text[i];
            if (ch >= 128u) continue;
            for (int row = 0; row < 5; ++row)
                for (int col = 0; col < 5; ++col) {
                    int px = labels.destination.x + (int)i * 6 + col;
                    int py = values.destination.y - 4 + row;
                    if (!(font[row * 128 + ch] & (0x10u >> col)) ||
                        px < 0 || px >= M11_FB_WIDTH ||
                        py < 0 || py >= M11_FB_HEIGHT) continue;
                    ++checked;
                    mismatches += framebuffer[py * M11_FB_WIDTH + px] !=
                                  palette.palette16[13];
                }
        }
        if (!checked || mismatches) {
            fprintf(stderr, "DM2 DOS skill label pixels: checked=%d mismatches=%d\n",
                    checked, mismatches);
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
    }
    for (int row = 0; row < placement.destination.h; ++row) {
        for (int col = 0; col < placement.destination.w; ++col) {
            uint8_t index = pixels[(size_t)(placement.source_y + row) *
                (size_t)width + (size_t)(placement.source_x + col)];
            size_t pos = (size_t)(placement.destination.y + row) *
                M11_FB_WIDTH + (size_t)(placement.destination.x + col);
            if ((summary.metadata.bits_per_pixel == 4u && index >= 16u) ||
                framebuffer[pos] != (summary.metadata.bits_per_pixel == 8u
                    ? index : summary.palette16[index])) ok = 0;
        }
    }
    if (M11_GameView_HandlePointerButtonRelease(view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view->dm2State.inventoryEyeHeld ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != selected) {
        fprintf(stderr, "DM2 eye release: held=%d hero=%d expected=%d\n",
                view->dm2State.inventoryEyeHeld,
                dm2_v1_runtime_get_inventory_eye_champion_index(), selected);
        ok = 0;
    }
    if (!ok) fprintf(stderr, "DM2 eye active image differs from authentic GDAT at %d,%d %dx%d\n",
                     placement.destination.x, placement.destination.y,
                     placement.destination.w, placement.destination.h);
    dm2_v1_asset_free_pixels(pixels);
    (void)profile;
    return ok;
}

static int dos_inventory_status_pixels_check(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_AssetLoader *loader,
    const uint8_t *framebuffer,
    uint8_t *overlay_mask,
    const uint8_t *prior_framebuffer,
    const uint8_t *panel_pixels,
    int panel_width,
    const DM2_V1_GdatRaw4BlitPlacement *panel_placement,
    const DM2_V1_InventoryPanelSurveyFrameReceipt *panel_frame)
{
    static const uint16_t fields[3] = {6u, 7u, 8u};
    static const uint16_t rects[3] = {0x1f4u, 0x1f5u, 0x1f6u};
    static const uint16_t bar_rects[3] = {0x1f0u, 0x1f1u, 0x1f3u};
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_InventoryPanelSurveyFrameReceipt survey;
    DM2_V1_SkprojectDrawFoodWaterPoisonPanelReceipt panel;
    DM2_V1_BootExpandedRectReceipt poison_raw4;
    DM2_V1_InterfaceRect viewport;
    int champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    int exact_labels = 1;
    int exact_bars = 1;

    memset(&survey, 0, sizeof(survey));
    if (!profile || !loader || !framebuffer || !overlay_mask ||
        !prior_framebuffer || !panel_pixels || panel_width <= 0 ||
        !panel_placement || !panel_frame || !panel_frame->valid ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 5u, 224, 136, &viewport) ||
        viewport.x < 0 || viewport.y < 0 ||
        viewport.x + 224 > M11_FB_WIDTH ||
        viewport.y + 136 > M11_FB_HEIGHT ||
        champion < 0 || champion >= 4 ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)champion, &hero) ||
        !dm2_v1_inventory_panel_survey_frame_receipt(loader, &survey) ||
        !survey.valid ||
        !dm2_v1_skproject_draw_food_water_poison_panel(
            hero.food, hero.water, hero.poison, &panel) || !panel.valid) {
        fprintf(stderr, "inventory status precondition failed: champion=%d profile=%p loader=%p\n",
                champion, (const void *)profile, (const void *)loader);
        return 0;
    }
    memset(&poison_raw4, 0, sizeof(poison_raw4));
    if (!dm2_v1_boot_query_expanded_rect_receipt(
            profile, 0x1f3u, &poison_raw4) || !poison_raw4.valid ||
        !poison_raw4.raw4_hash || poison_raw4.rect.w <= 0 ||
        poison_raw4.rect.h <= 0) {
        fputs("authentic DOS RAW4 poison bar rect 0x1f3 is unavailable\n",
              stderr);
        return 0;
    }

    for (int label = 0; label < 3; ++label) {
        DM2_V1_QueryGdatSummaryImageReceipt image;
        DM2_V1_InterfaceRect rect;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *pixels = NULL;
        int16_t source_x = 0, source_y = 0;
        int width = 0, height = 0;
        memset(&image, 0, sizeof(image));
        memset(&rect, 0, sizeof(rect));
        if (!dm2_v1_query_gdat_summary_image_receipt(
                loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0,
                fields[label], &image) || !image.accepted ||
            image.colors != 16u ||
            !(pixels = dm2_v1_asset_load_image_field(
                  loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0,
                  fields[label], &width, &height, &format)) ||
            !dm2_v1_boot_query_blit_rect_details(
                profile, rects[label], width, height, &rect,
                &source_x, &source_y)) {
            fprintf(stderr, "inventory status label %d material unavailable\n", label);
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        if ((format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
             format != DM2_IMG_FMT_IMG9) ||
            (image.metadata.bits_per_pixel != 4u &&
             image.metadata.bits_per_pixel != 8u) ||
            source_x < 0 || source_y < 0 || source_x + rect.w > width ||
            source_y + rect.h > height || rect.x < 0 || rect.y < 0 ||
            rect.w <= 0 || rect.h <= 0 || rect.x + rect.w > M11_FB_WIDTH ||
            rect.y + rect.h > M11_FB_HEIGHT) {
            fprintf(stderr,
                    "inventory status label %d geometry invalid: image=%dx%d rect=%d,%d %dx%d src=%d,%d format=%d\n",
                    label, width, height, rect.x, rect.y,
                    rect.w, rect.h, source_x, source_y, (int)format);
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        /* RAW4 status rectangles are local to the DOS viewport page. */
        rect.x += viewport.x;
        rect.y += viewport.y;
        if (rect.x < 0 || rect.y < 0 ||
            rect.x + rect.w > M11_FB_WIDTH ||
            rect.y + rect.h > M11_FB_HEIGHT) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        if (label == 2 && hero.poisoned == 0) {
            /* Verify suppression against the actual panel underlay, not just
             * the state receipt: zero count must leave no poison label art. */
            for (int y = 0; y < rect.h; ++y) {
                for (int x = 0; x < rect.w; ++x) {
                    const int screen_x = rect.x + x;
                    const int screen_y = rect.y + y;
                    size_t offset = (size_t)screen_y * M11_FB_WIDTH +
                                    (size_t)screen_x;
                    uint8_t expected = prior_framebuffer[offset];
                    if (screen_x >= viewport.x + panel_placement->destination.x &&
                        screen_y >= viewport.y + panel_placement->destination.y &&
                        screen_x < viewport.x + panel_placement->destination.x +
                                   panel_placement->destination.w &&
                        screen_y < viewport.y + panel_placement->destination.y +
                                   panel_placement->destination.h) {
                        int panel_x = panel_placement->source_x + screen_x - viewport.x -
                                      panel_placement->destination.x;
                        int panel_y = panel_placement->source_y + screen_y - viewport.y -
                                      panel_placement->destination.y;
                        uint8_t panel_index = panel_pixels[
                            (size_t)panel_y * (size_t)panel_width +
                            (size_t)panel_x];
                        expected = panel_frame->palette16[panel_index & 15u];
                    }
                    if (framebuffer[offset] != expected) {
                        exact_labels = 0;
                        fprintf(stderr,
                                "zero poison counter drew label pixels at %d,%d\n",
                                screen_x, screen_y);
                        y = rect.h;
                        break;
                    }
                }
            }
            dm2_v1_asset_free_pixels(pixels);
            continue;
        }
        for (size_t i = 0u; i < (size_t)width * (size_t)height; ++i) {
            if (image.metadata.bits_per_pixel == 4u && pixels[i] >= 16u) {
                fprintf(stderr,
                        "inventory status label %d index exceeds local palette: %u\n",
                        label, pixels[i]);
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
        }
        for (int y = 0; y < rect.h; ++y)
            memset(overlay_mask + (size_t)(rect.y + y) * M11_FB_WIDTH +
                       (size_t)rect.x,
                   1, (size_t)rect.w);
        for (int y = 0; y < rect.h; ++y) {
            for (int x = 0; x < rect.w; ++x) {
                uint8_t index = pixels[(size_t)(source_y + y) *
                                       (size_t)width +
                                       (size_t)(source_x + x)];
                const uint8_t expected = image.metadata.bits_per_pixel == 8u
                    ? index : image.palette16[index];
                if (index != 0x0cu &&
                    framebuffer[(size_t)(rect.y + y) * M11_FB_WIDTH +
                                (size_t)(rect.x + x)] !=
                        expected) {
                    exact_labels = 0;
                    fprintf(stderr,
                            "label %d mismatch at %d,%d: got=%u expected=%u index=%u\n",
                            label, rect.x + x, rect.y + y,
                            framebuffer[(size_t)(rect.y + y) * M11_FB_WIDTH +
                                        (size_t)(rect.x + x)],
                            expected, index);
                    y = rect.h;
                    break;
                }
                if (index == 0x0cu) {
                    const int screen_x = rect.x + x;
                    const int screen_y = rect.y + y;
                    const size_t screen_offset =
                        (size_t)screen_y * M11_FB_WIDTH + (size_t)screen_x;
                    uint8_t expected_underlay = prior_framebuffer[screen_offset];
                    if (screen_x >= viewport.x + panel_placement->destination.x &&
                        screen_y >= viewport.y + panel_placement->destination.y &&
                        screen_x < viewport.x + panel_placement->destination.x +
                                   panel_placement->destination.w &&
                        screen_y < viewport.y + panel_placement->destination.y +
                                   panel_placement->destination.h) {
                        int source_x = panel_placement->source_x + screen_x - viewport.x -
                                       panel_placement->destination.x;
                        int source_y = panel_placement->source_y + screen_y - viewport.y -
                                       panel_placement->destination.y;
                        uint8_t source_index = panel_pixels[
                            (size_t)source_y * (size_t)panel_width +
                            (size_t)source_x];
                        expected_underlay =
                            panel_frame->palette16[source_index & 0x0fu];
                    }
                    if (framebuffer[screen_offset] != expected_underlay) {
                        exact_labels = 0;
                        fprintf(stderr,
                                "label %d transparent underlay mismatch at %d,%d: got=%u expected=%u\n",
                                label, screen_x, screen_y,
                                framebuffer[screen_offset], expected_underlay);
                    }
                }
            }
        }
        dm2_v1_asset_free_pixels(pixels);
    }

    for (int bar = 0; bar < 3; ++bar) {
        const int16_t value = bar == 0 ? hero.food :
                              bar == 1 ? hero.water : hero.poison;
        const int16_t color = bar == 0 ? 5 : bar == 1 ? 14 : 8;
        const int16_t floor = bar == 2 ? 0 : -1024;
        const int16_t ceiling = bar == 2 ? 0x0c00 : 0x0800;
        DM2_V1_InterfaceRect rect;
        DM2_V1_SkprojectDrawPowerStatBarReceipt plan;
        int32_t ratio = ((int32_t)value - floor) * 10000 /
                        ((int32_t)ceiling - floor);
        memset(&rect, 0, sizeof(rect));
        memset(&plan, 0, sizeof(plan));
        if (bar == 2 && hero.poisoned == 0) continue;
        if (ratio > 10000) ratio = 10000;
        if ((ratio > 0 && !dm2_v1_boot_query_scale_rect(
                profile, bar_rects[bar], ratio, 10000, &rect)) ||
            !dm2_v1_skproject_draw_power_stat_bar(
                value, bar_rects[bar], (uint16_t)color, floor, 0, 1,
                &plan) || !plan.valid) {
            fprintf(stderr, "inventory status bar %d material unavailable\n", bar);
            return 0;
        }
        if (ratio <= 0) continue;
        rect.x += viewport.x;
        rect.y += viewport.y;
        if (rect.x < 0 || rect.y < 0 || rect.w <= 0 || rect.h <= 0 ||
            rect.x + rect.w > M11_FB_WIDTH || rect.y + rect.h > M11_FB_HEIGHT)
            return 0;
        const uint8_t foreground = survey.palette16[plan.selected_color & 15u];
        const uint8_t background = survey.palette16[0];
        for (int y = 0; y < rect.h; ++y) {
            for (int x = 0; x < rect.w; ++x) {
                const int bg_x = rect.x + x + 2;
                const int bg_y = rect.y + y + 2;
                if (bg_x >= 0 && bg_x < M11_FB_WIDTH &&
                    bg_y >= 0 && bg_y < M11_FB_HEIGHT) {
                    overlay_mask[(size_t)bg_y * M11_FB_WIDTH +
                                 (size_t)bg_x] = 1u;
                    if ((bg_x < rect.x || bg_x >= rect.x + rect.w ||
                         bg_y < rect.y || bg_y >= rect.y + rect.h) &&
                        framebuffer[(size_t)bg_y * M11_FB_WIDTH +
                                    (size_t)bg_x] != background) {
                        exact_bars = 0;
                        fprintf(stderr,
                                "bar %d border mismatch at %d,%d: got=%u expected=%u\n",
                                bar, bg_x, bg_y,
                                framebuffer[(size_t)bg_y * M11_FB_WIDTH +
                                            (size_t)bg_x], background);
                    }
                }
            }
        }
        for (int y = 0; y < rect.h; ++y) {
            for (int x = 0; x < rect.w; ++x) {
                size_t offset = (size_t)(rect.y + y) * M11_FB_WIDTH +
                                (size_t)(rect.x + x);
                overlay_mask[offset] = 1u;
                if (offset >= M11_FB_WIDTH * M11_FB_HEIGHT ||
                    framebuffer[offset] != foreground) {
                    exact_bars = 0;
                    fprintf(stderr,
                            "bar %d mismatch at %d,%d: got=%u expected=%u\n",
                            bar, rect.x + x, rect.y + y,
                            offset < M11_FB_WIDTH * M11_FB_HEIGHT
                                ? framebuffer[offset] : 255u,
                            foreground);
                    y = rect.h;
                    break;
                }
            }
        }
    }
    return exact_labels && exact_bars;
}

static int dos_poison_resume_candidate_check(
    M11_GameViewState *view, const char *archive, uint8_t *framebuffer,
    int poisoned_count)
{
    DM2_V1_BootProfile *profile;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_InventoryPanelSurveyFrameReceipt panel_frame;
    DM2_V1_GdatRaw4BlitPlacement placement;
    DM2_V1_DungeonInputOwner input_owner;
    const DM2_V1_AssetLoader *loader;
    uint8_t *panel_pixels = NULL;
    uint8_t *overlay_mask = NULL;
    uint8_t *prior_frame = NULL;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    char save_path[1024];
    int width = 0, height = 0;
    int ok = 0;

    memset(&hero, 0, sizeof(hero));

    if (!view || !archive || !framebuffer ||
        !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile)) return 0;
    loader = dm2_v1_boot_asset_loader(profile);
    if (!loader) return 0;
    if (snprintf(save_path, sizeof(save_path), "%s::data/sksave1.dat",
                 archive) >= (int)sizeof(save_path)) return 0;
    memset(&launch, 0, sizeof(launch));
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path) ||
        !(candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
              profile->game_load_runtime_session_candidate) ||
        candidate->party.heros_in_party < 1) {
        fputs("FAIL: authentic retail SKSAVE did not prepare a resume candidate\n",
              stderr);
        return 0;
    }

    /* Mutate only the retained in-memory candidate. The retail save and
     * archive remain read-only; commit publishes this test fixture to M11. */
    candidate->party.hero[0].poisoned = (int8_t)poisoned_count;
    candidate->party.hero[0].poison = poisoned_count ? 0x0600 : 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(profile)) {
        fputs("FAIL: mutated retail SKSAVE candidate did not commit\n", stderr);
        return 0;
    }
    /* Select the DOS portrait through event 7. The source event opens the
     * character sheet, so a second host toggle would close it. */
    view->dm2State.startup_menu_active = 0;
    view->dm2State.level_loaded = 1;
    if (!dm2_v1_dungeon_input_owner_init(&input_owner, profile->graphics_md5) ||
        !dos_click_source_event(view, &input_owner, 7u, 0) ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0) {
        fputs("FAIL: resumed poison fixture could not select hero 0 through source input\n",
              stderr);
        return 0;
    }
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    prior_frame = (uint8_t *)malloc(M11_FB_WIDTH * M11_FB_HEIGHT);
    overlay_mask = (uint8_t *)calloc(1u, M11_FB_WIDTH * M11_FB_HEIGHT);
    if (!prior_frame || !overlay_mask) goto done;
    memcpy(prior_frame, framebuffer, M11_FB_WIDTH * M11_FB_HEIGHT);
    if (!view->inventoryPanelActive) {
        fputs("FAIL: DOS portrait event did not open inventory after candidate Resume\n",
              stderr);
        goto done;
    }
    memset(framebuffer, 0, M11_FB_WIDTH * M11_FB_HEIGHT);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&panel_frame, 0, sizeof(panel_frame));
    memset(&placement, 0, sizeof(placement));
    if (!dm2_v1_inventory_panel_survey_frame_receipt(loader, &panel_frame) ||
        !panel_frame.valid ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, panel_frame.expanded_rect_index,
            panel_frame.decoded_width, panel_frame.decoded_height,
            &placement) ||
        !(panel_pixels = dm2_v1_asset_load_image_field(
              loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 1,
              &width, &height, &format)) ||
        width != panel_frame.decoded_width || height != panel_frame.decoded_height ||
        format != panel_frame.format ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.poisoned != poisoned_count ||
        hero.poison != (poisoned_count ? 0x0600 : 0) ||
        !dos_inventory_status_pixels_check(
            profile, loader, framebuffer, overlay_mask, prior_frame,
            panel_pixels, width, &placement, &panel_frame)) {
        fprintf(stderr,
                "FAIL: poisoned count %d produced incorrect DOS label/bar pixels (live count=%d poison=%d)\n",
                poisoned_count, hero.poisoned, hero.poison);
        goto done;
    }
    printf("PASS: mutated in-memory retail SKSAVE candidate with poisoned=%d has correct DOS inventory label/bar through M11 input\n",
           poisoned_count);
    ok = 1;
done:
    dm2_v1_asset_free_pixels(panel_pixels);
    free(overlay_mask);
    free(prior_frame);
    return ok;
}

static int dos_wall_generator_real_media_check(
    M11_GameViewState *view, const char *archive)
{
    DM2_V1_BootProfile *profile;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_GameState *game;
    DM2_V1_G1RuntimeMapActuatorReceipt roots;
    DM2_V1_RuntimeCreatureRecordReceipt spawned;
    DM2_V1_SourceTimer timer;
    const uint8_t *spawned_raw;
    int spawned_raw_size = 0;
    char save_path[1024];
    int16_t creature_before = DM2_V1_RECORD_HANDLE_NULL;
    int16_t creature_after = DM2_V1_RECORD_HANDLE_NULL;
    int party_x = -1, party_y = -1, found = 0;
    int relay_found = 0, tick_generator_found = 0;
    uint32_t due_tick;
    if (!view || !archive ||
        !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile) ||
        snprintf(save_path, sizeof(save_path), "%s::data/sksave0.dat",
                 archive) >= (int)sizeof(save_path)) return 0;
    memset(&launch, 0, sizeof(launch));
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path) ||
        !dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !(dungeon = (DM2_V1_DungeonData *)profile->dungeon_data) ||
        !(game = (DM2_V1_GameState *)profile->dm2_state)) return 0;
    memset(&roots, 0, sizeof(roots));
    if (!dm2_v1_dungeon_collect_file_header_runtime_map_actuators(
            dungeon, 1, &roots) || !roots.committed) return 0;
    for (int i = 0; i < roots.actuator_root_count; ++i) {
        const DM2_V1_G1DirectActuatorRoot *actuator = &roots.actuators[i];
        if (actuator->x == 14 && actuator->y == 7 &&
            actuator->direction == 3 &&
            actuator->actuator_type == DM2_ACTU_CREATURE_GENERATOR &&
            actuator->actuator_data == 42 &&
            actuator->control_word == 0x03a4u &&
            actuator->target_x == 8 && actuator->target_y == 6) {
            found = 1;
        }
        if (actuator->x == 12 && actuator->y == 13 &&
            actuator->direction == 0 &&
            actuator->actuator_type == DM2_ACTU_RELAY_2 &&
            actuator->control_word == 0x0084u &&
            actuator->target_x == 14 && actuator->target_y == 10 &&
            actuator->target_direction == 3)
            relay_found = 1;
        if (actuator->x == 14 && actuator->y == 10 &&
            actuator->direction == 3 &&
            actuator->actuator_type == DM2_ACTU_TICK_GENERATOR &&
            actuator->actuator_data == 128 &&
            actuator->control_word == 0x0084u &&
            actuator->target_x == 14 && actuator->target_y == 7 &&
            actuator->target_direction == 3)
            tick_generator_found = 1;
    }
    if (!found || !relay_found || !tick_generator_found ||
        dm2_v1_dungeon_get_square_type(dungeon, 1, 14, 7) != 0 ||
        dm2_v1_dungeon_get_square_type(dungeon, 1, 8, 6) != 1) return 0;
    for (int x = 0; x < dungeon->level_widths[1] && party_x < 0; ++x)
        for (int y = 0; y < dungeon->level_heights[1]; ++y)
            if ((x != 8 || y != 6) &&
                dm2_v1_dungeon_get_square_type(dungeon, 1, x, y) == 1) {
                party_x = x;
                party_y = y;
                break;
            }
    if (party_x < 0) return 0;
    /* Only the test fixture changes the resumed pose. The DB3 record,
     * dungeon and save bytes remain authentic and read-only. */
    dm2_v1_runtime_set_position(1, party_x, party_y, 0);
    if (game->current_level != 1 ||
        !dm2_v1_runtime_query_creature_at(1, 8, 6, &creature_before) ||
        creature_before != DM2_V1_RECORD_HANDLE_NULL) return 0;
    due_tick = (uint32_t)dm2_v1_runtime_get_tick_count() + 1u;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = (due_tick & DM2_V1_SOURCE_TIMER_TICK_MASK) |
                          (1u << 24);
    timer.type = 0x04u;
    timer.value_a = (int16_t)(14u | (7u << 8));
    timer.value_b = (int16_t)(3u | (1u << 8));
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
        DM2_V1_SOURCE_TIMER_OK) return 0;
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_query_creature_at(1, 8, 6, &creature_after) ||
        creature_after != DM2_V1_RECORD_HANDLE_NULL) return 0;
    /* Exercise the original map-1 relay and tick generator, rather than
     * sending the creature generator's message directly a second time. */
    due_tick = (uint32_t)dm2_v1_runtime_get_tick_count() + 1u;
    timer.ticks_and_map = (due_tick & DM2_V1_SOURCE_TIMER_TICK_MASK) |
                          (1u << 24);
    timer.value_a = (int16_t)(12u | (13u << 8));
    timer.value_b = 0;
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
        DM2_V1_SOURCE_TIMER_OK) return 0;
    for (int i = 0; i < 260; ++i) {
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_query_creature_at(1, 8, 6, &creature_after))
            return 0;
        if (creature_after != DM2_V1_RECORD_HANDLE_NULL) break;
    }
    if (!dm2_v1_runtime_query_creature_at(1, 8, 6, &creature_after) ||
        creature_after == DM2_V1_RECORD_HANDLE_NULL ||
        !dm2_v1_runtime_creature_record_receipt(
            creature_after, &spawned) || !spawned.valid ||
        spawned.creature_type != 42 || spawned.base_hp == 0 ||
        spawned.hp < spawned.base_hp ||
        spawned.hp > spawned.base_hp + (spawned.base_hp >> 3) ||
        spawned.caii_slot == 0xffu) {
        fprintf(stderr, "FAIL: DOS wall generator did not publish DB4/CAII (record=%d)\n",
                creature_after);
        return 0;
    }
    spawned_raw = dm2_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)creature_after, NULL, NULL, &spawned_raw_size);
    if (!spawned_raw || spawned_raw_size < 10 ||
        ((uint16_t)spawned_raw[8] | ((uint16_t)spawned_raw[9] << 8)) != 7u)
        return 0;
    puts("PASS: authentic DOS wall relay and tick generator create a live DB4/CAII creature");
    return 1;
}

static int dos_ornate_sound_real_media_check(M11_GameViewState *view,
                                              const char *archive)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_BootProfile *profile;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SourceTimer timer;
    DM2_V1_RuntimeOrnateSoundReceipt sound;
    DM2_DosSquareOwnerCheck owner;
    const uint8_t *record;
    uint8_t floor_gfx[16];
    uint16_t gdat_delay = 0xffffu;
    uint16_t expected_delay;
    int floor_count, gfx_index, party_x = -1, party_y = -1;
    char save_path[1024];

    if (!view || !archive ||
        !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile) ||
        snprintf(save_path, sizeof(save_path), "%s::data/sksave0.dat",
                 archive) >= (int)sizeof(save_path)) return 0;
    memset(&launch, 0, sizeof(launch));
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path) ||
        !dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader)
        return 0;
    record = dm2_v1_record_pool_address(pools, (int16_t)0x0e88);
    memset(&owner, 0, sizeof(owner));
    owner.object = 0x0e88u;
    if (!record || dm2_actu_type(record) != DM2_ACTU_ORNATE_ANIMATOR_2 ||
        !dm2_actu_sound_effect(record) || dm2_actu_active_status(record) ||
        dm2_v1_dungeon_get_square_type(dungeon, 22, 7, 5) != 1 ||
        dm2_v1_dungeon_walk_square_things(
            dungeon, 22, 7, 5, 256, dos_count_square_owner, &owner) < 0 ||
        owner.matches != 1) return 0;
    floor_count = dm2_v1_dungeon_get_map_floor_gfx_list(
        dungeon, 22, floor_gfx, (int)sizeof(floor_gfx));
    gfx_index = (dm2_actu_w4(record) >> 12) & 0x0f;
    if (floor_count <= 0 || gfx_index <= 0 || gfx_index > floor_count)
        return 0;
    (void)dm2_v1_query_gdat_entry_data_index(
        loader, 0x0au, floor_gfx[gfx_index - 1],
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x88u, &gdat_delay);
    expected_delay = (uint16_t)(gdat_delay + 1u);
    for (int x = 0; x < dungeon->level_widths[22] && party_x < 0; ++x)
        for (int y = 0; y < dungeon->level_heights[22]; ++y)
            if (dm2_v1_dungeon_get_square_type(dungeon, 22, x, y) == 1) {
                party_x = x;
                party_y = y;
                break;
            }
    if (party_x < 0) return 0;
    party_x = 7;
    party_y = 5;
    /* A test-selected pose loads map-22 graphics at the animator tile. */
    dm2_v1_runtime_set_position(22, party_x, party_y, 0);
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = (22u << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x04u;
    timer.value_a = (int16_t)(7u | (5u << 8));
    timer.value_b = 0;
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
        DM2_V1_SOURCE_TIMER_OK) return 0;
    dm2_v1_runtime_tick();
    record = dm2_v1_record_pool_address(pools, (int16_t)0x0e88);
    memset(&owner, 0, sizeof(owner));
    owner.object = 0x0e88u;
    if (!record || !dm2_actu_active_status(record) ||
        dm2_v1_dungeon_walk_square_things(
            dungeon, 22, 7, 5, 256, dos_count_square_owner, &owner) < 0 ||
        owner.matches != 1 ||
        !dm2_v1_runtime_last_ornate_sound_receipt(&sound) || !sound.valid ||
        sound.requested_delay != expected_delay ||
        sound.priority != 0x8cu || sound.volume != 0x80u ||
        sound.category != 0x0au ||
        sound.decoration != floor_gfx[gfx_index - 1] ||
        sound.gfx_index != gfx_index ||
        sound.gdat_delay_found || sound.gdat_delay_value != 0u ||
        sound.rejected_map_gate || !sound.queue_valid ||
        !sound.queued_positional || sound.timer_pending ||
        sound.timer_enqueued || sound.play_requested) return 0;
    printf("PASS: original DOS map-22 ornate animator requests delay %u and queues positional sound\n",
           (unsigned)expected_delay);
    return 1;
}

static int dos_unnamed_save_items_real_media_check(M11_GameViewState *view,
                                           const char *archive,
                                           uint8_t *framebuffer)
{
    DM2_V1_BootProfile *profile;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_ViewportM11FrameReceipt frame;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    DM2_V1_SessionState session;
    DM2_V1_RuntimeItemRenderReceipt last_item;
    DM2_V1_RuntimeViewportClickReceipt hit;
    DM2_DosSquareOwnerCheck floor_owner;
    char save_path[1024];
    uint16_t link;
    int saved_item_found = 0, click_x = -1, click_y = -1;
    int stowed_champion = -1, stowed_slot = -1;

    if (!view || !archive || !framebuffer ||
        !(profile = (DM2_V1_BootProfile *)view->dm2BootProfile) ||
        snprintf(save_path, sizeof(save_path), "%s::data/sksave0.dat",
                 archive) >= (int)sizeof(save_path)) return 0;
    memset(&launch, 0, sizeof(launch));
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path) ||
        !(source = profile->sksave_game_load_source) ||
        !dm2_v1_sksave_map_owner_tile_record_link(
            &source->map_owner, 3, 19, 7, &link)) return 0;
    /* This floor item belongs to SKSAVE0's mutable map, unlike the former
     * water handles from the separate New Game fixture. */
    for (int count = 0; count < 256 && link != 0xfffeu &&
         link != 0xffffu; ++count) {
        int16_t next;
        if (link == 0x1411u) ++saved_item_found;
        if (!dm2_v1_record_pool_next_link(&source->record_pools,
                (int16_t)link, &next)) return 0;
        link = (uint16_t)next;
    }
    if (saved_item_found != 1 || link != 0xfffeu ||
        !dm2_v1_boot_commit_sksave_resume_session(profile)) return 0;
    dm2_v1_runtime_set_position(3, 19, 8, 0);
    view->dm2State.party_x = 19;
    view->dm2State.party_y = 8;
    view->dm2State.party_dir = 0;
    view->dm2State.startup_menu_active = 0;
    view->dm2State.level_loaded = 1;
    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&frame, 0, sizeof(frame));
    memset(&ownership, 0, sizeof(ownership));
    memset(&last_item, 0, sizeof(last_item));
    (void)dm2_v1_runtime_last_m11_frame_receipt(&frame);
    (void)dm2_v1_runtime_last_frame_ownership(&ownership);
    memset(&session, 0, sizeof(session));
    (void)dm2_v1_runtime_get_session_snapshot(&session);
    (void)dm2_v1_runtime_last_item_render_receipt(&last_item);
    if (dm2_v1_session_validate(&session) ||
        !session.original_champion_records_valid ||
        !dm2_v1_runtime_dm2_viewport_session_identity(&session) ||
        !frame.valid || !frame.item_material_plan_required ||
        !frame.item_material_plan_consumed || !last_item.valid ||
        last_item.source_kind != 1 || last_item.object_id != 0x1411u ||
        ownership.item_gdat_blits < 1) return 0;
    for (int y = 0; y < M11_FB_HEIGHT; ++y)
        for (int x = 0; x < M11_FB_WIDTH; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1 &&
                hit.object_id == 0x1411) return 0;
    /* On the source cell-3 side, this direction-0 item has no click zone.
     * A same-square pose uses cell 0 and can test its pickup separately. */
    dm2_v1_runtime_set_position(3, 19, 7, 0);
    view->dm2State.party_x = 19;
    view->dm2State.party_y = 7;
    view->dm2State.party_dir = 0;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    for (int y = 0; y < M11_FB_HEIGHT && click_x < 0; ++y)
        for (int x = 0; x < M11_FB_WIDTH; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1 &&
                hit.object_id == 0x1411) {
                click_x = x;
                click_y = y;
                break;
            }
    if (click_x < 0) {
        fprintf(stderr, "saved item same-square click absent; hand=%04x\n",
                dm2_v1_runtime_get_leader_hand_object());
        return 0;
    }
    /* SKSAVE0 carries another item in hand. Stow it through CHARSHEET before
     * C080 takes the floor item; this keeps the original record owned. */
    if (dm2_v1_runtime_get_leader_hand_object() != 0x280cu ||
        M11_GameView_HandleInput(view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW || !view->inventoryPanelActive) return 0;
    stowed_champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    if (stowed_champion < 0 || stowed_champion >=
            dm2_v1_runtime_get_champion_count()) return 0;
    for (int slot = 13; slot < 30; ++slot) {
        int sx, sy;
        uint32_t object = dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)stowed_champion, (uint8_t)slot);
        if (object != 0u && object != 0xffffu) continue;
        if (!dos_inventory_source_rect_unique_point(
                profile, 8 + slot, &sx, &sy)) continue;
        if (M11_GameView_HandlePointerButton(
                view, sx, sy, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)stowed_champion, (uint8_t)slot) != 0x280cu)
            return 0;
        stowed_slot = slot;
        break;
    }
    if (stowed_slot < 0 ||
        M11_GameView_HandleInput(view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW || view->inventoryPanelActive) return 0;
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dm2_v1_runtime_route_viewport_click(click_x, click_y, &hit) ||
        !hit.accepted || hit.target_kind != 1 ||
        hit.object_id != 0x1411 ||
        M11_GameView_HandlePointerButton(
            view, click_x, click_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x1411u ||
        dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)stowed_champion, (uint8_t)stowed_slot) != 0x280cu ||
        !dm2_v1_runtime_get_session_snapshot(&session) ||
        session.original_leader_hand_object != 0x1411u ||
        ((const DM2_ChampionRecord *)session.champion_data[stowed_champion])
            ->inventory[stowed_slot] != 0x280cu) return 0;
    memset(&floor_owner, 0, sizeof(floor_owner));
    floor_owner.object = 0x1411u;
    if (dm2_v1_dungeon_walk_square_things(
            (DM2_V1_DungeonData *)profile->dungeon_data, 3, 19, 7, 256,
            dos_count_square_owner, &floor_owner) < 0 ||
        floor_owner.matches != 0) return 0;
    printf("PASS: original DOS unnamed save renders and picks up item %04x through %d item blits\n",
           last_item.object_id, ownership.item_gdat_blits);
    return 1;
}

static int dos_spell_flask_failure_view_check(
    M11_GameViewState *view, const char *archive, uint8_t *framebuffer)
{
    DM2_V1_BootProfile *profile = view
        ? (DM2_V1_BootProfile *)view->dm2BootProfile : NULL;
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSpellFailureGdatReceipt image = {0};
    DM2_V1_QueryGdatSummaryImageReceipt summary = {0};
    DM2_V1_GdatRaw4BlitPlacement placement = {0};
    const DM2_V1_AssetLoader *loader;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t baseline[M11_FB_BYTES];
    uint8_t *pixels = NULL;
    char save[1024];
    int width = 0, height = 0, matched = 0, changed = 0, cleared = 0;
    int ok = 0, stage = 0;

    if (!profile || !archive || !framebuffer ||
        snprintf(save, sizeof(save), "%s::data/sksave1.dat", archive) >=
            (int)sizeof(save)) return 0;
    launch.profile = profile;
    stage = 1;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save) ||
        !(candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
            profile->game_load_runtime_session_candidate) ||
        candidate->party.heros_in_party < 1 ||
        candidate->party.hero[0].curHP <= 0) goto done;
    /* Match the separate SKSAVE1 no-flask transaction fixture. Only the
     * retained candidate changes; the original archive stays read-only. */
    candidate->party.hero[0].curMP = 999;
    candidate->party.hero[0].maxMP = 999;
    for (int major = 0; major < 5; ++major)
        for (int minor = 0; minor < 4; ++minor)
            candidate->party.hero[0].skill[major][minor] = 1000000;
    candidate->party.hero[0].item[0] = -1;
    candidate->party.hero[0].item[1] = -1;
    candidate->leader_hand_record = -1;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(profile)) goto done;
    view->dm2State.startup_menu_active = 0;
    view->dm2State.level_loaded = 1;
    view->dm2State.party_x = dm2_v1_runtime_get_party_x();
    view->dm2State.party_y = dm2_v1_runtime_get_party_y();
    view->dm2State.party_dir = dm2_v1_runtime_get_party_dir();
    view->dm1SpellCasting.magicCasterIndex = 0;
    if (!dm2_v1_runtime_activate_action_hand(0, 0)) goto done;
    stage = 3;
    if (!M11_GameView_OpenSpellPanel(view)) goto done;
    stage = 4;
    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    memcpy(baseline, framebuffer, sizeof(baseline));
    view->spellBuffer.runeCount = 3;
    view->spellBuffer.runes[0] = DM2_RUNE_YA;
    view->spellBuffer.runes[1] = DM2_RUNE_YA;
    view->spellBuffer.runes[2] = DM2_RUNE_BRO;
    stage = 5;
    if (!M11_GameView_CastSpell(view) ||
        dm2_v1_runtime_last_spell_failure_class() != 0x30 ||
        !view->dm2SpellFailureImageActive ||
        view->inspectTitle[0] != '\0' ||
        view->inspectDetail[0] != '\0' ||
        view->dm2SpellFailureImageExpiresTick <=
            dm2_v1_runtime_get_tick_count() ||
        !dm2_v1_runtime_last_spell_failure_gdat_receipt(&image) ||
        !image.valid || image.destination_rect != 0x5c) goto done;
    stage = 6;
    loader = dm2_v1_boot_asset_loader(profile);
    if (!loader || !dm2_v1_query_gdat_summary_image_receipt(
            loader, image.category, image.entry_index, image.image_field,
            &summary) || !summary.accepted ||
        (summary.metadata.bits_per_pixel != 4u &&
         summary.metadata.bits_per_pixel != 8u) ||
        !(pixels = dm2_v1_asset_load_image_field(
            loader, image.category, image.entry_index, image.image_field,
            &width, &height, &format)) ||
        !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, image.destination_rect, width, height, &placement) ||
        placement.destination.x < 0 || placement.destination.y < 0 ||
        placement.source_x < 0 || placement.source_y < 0 ||
        placement.source_x + placement.destination.w > width ||
        placement.source_y + placement.destination.h > height ||
        placement.destination.x + placement.destination.w > M11_FB_WIDTH ||
        placement.destination.y + placement.destination.h > M11_FB_HEIGHT)
        goto done;
    stage = 7;
    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    for (int y = 0; y < placement.destination.h; ++y) {
        for (int x = 0; x < placement.destination.w; ++x) {
            uint8_t source = pixels[(size_t)(placement.source_y + y) *
                (size_t)width + (size_t)(placement.source_x + x)];
            if (summary.metadata.bits_per_pixel == 4u && source >= 16u)
                goto done;
            uint8_t expected = summary.metadata.bits_per_pixel == 8u
                ? source : summary.palette16[source];
            size_t offset = (size_t)(placement.destination.y + y) *
                M11_FB_WIDTH + (size_t)(placement.destination.x + x);
            if (framebuffer[offset] != expected) goto done;
            ++matched;
            changed += baseline[offset] != framebuffer[offset];
        }
    }
    if (matched < 100 || changed < 10) goto done;
    stage = 8;
    while (dm2_v1_runtime_get_tick_count() <
           view->dm2SpellFailureImageExpiresTick)
        dm2_v1_runtime_tick();
    memset(framebuffer, 0, M11_FB_BYTES);
    M11_GameView_Draw(view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (view->dm2SpellFailureImageActive) goto done;
    for (int y = 0; y < placement.destination.h; ++y) {
        for (int x = 0; x < placement.destination.w; ++x) {
            uint8_t source = pixels[(size_t)(placement.source_y + y) *
                (size_t)width + (size_t)(placement.source_x + x)];
            if (summary.metadata.bits_per_pixel == 4u && source >= 16u)
                goto done;
            uint8_t expected = summary.metadata.bits_per_pixel == 8u
                ? source : summary.palette16[source];
            size_t offset = (size_t)(placement.destination.y + y) *
                M11_FB_WIDTH + (size_t)(placement.destination.x + x);
            cleared += framebuffer[offset] != expected;
        }
    }
    if (cleared < 10) goto done;
    ok = 1;
done:
    dm2_v1_asset_free_pixels(pixels);
    if (!ok) fprintf(stderr,
        "FAIL: DOS SKSAVE1 no-flask M11 image pixels/lifetime (stage=%d matched=%d changed=%d cleared=%d active=%d)\n",
        stage, matched, changed, cleared,
        view ? view->dm2SpellFailureImageActive : -1);
    return ok;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const char *fmtowns_archive = getenv("FIRESTAFF_DM2_FMTOWNS_ARCHIVE");
    const char *amiga_archive = getenv("FIRESTAFF_DM2_AMIGA_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_StartupMenuPointerLayout layout;
    DM2_V1_BootRuntimeReceipt runtime;
    DM2_V1_DungeonInputOwner input_owner;
    DM2_V1_DungeonInputReceipt input_receipt;
    uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
    int draw_count;

    if (!file_readable(archive)) {
        puts("SKIP: authentic DM2 DOS archive is not staged");
        return 77;
    }
    if (argc == 2 && strcmp(argv[1], "--dos-options-only") == 0) {
        if (!dos_resume_option_mode_fixture(archive, framebuffer)) {
            fputs("FAIL: DOS character-sheet option fixture\n", stderr);
            return 1;
        }
        puts("PASS: DOS character-sheet option masks, pictures and selection reset");
        return 0;
    }
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    /* Preserve the retail ZIP as the selected source owner.  M11 resolves
     * GRAPHICS.DAT and DUNGEON.DAT through this virtual archive path in RAM;
     * it must not depend on a pre-extracted directory. */
    spec.dataDir = archive;
    /* Match a normal launcher start: IBMIOP owns INTRO.MVE before SKULL's
     * startup menu becomes interactive.  The test fast-forwards only the
     * host clock; M11 still admits and presents every source frame in order. */
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fputs("FAIL: DM2 DOS retail archive did not enter M11\n", stderr);
        return 1;
    }
    view.bootProbeFastForward = 1;
    for (draw_count = 0; draw_count < 220 &&
                         !view.dm2DosMveIntroComplete; ++draw_count) {
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    }
    /* The retail MVE contains 217 display boundaries.  After its last page
     * has been presented, one further draw must release IBMIOP and render
     * SKULL's real GDAT menu rather than leaving a black frame or starting a
     * dungeon without its source menu. */
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.dm2DosMveIntroComplete || view.dm2DosMveIntroActive ||
        view.dm2DosMveIntroRejected || !view.dm2State.startup_menu_active ||
        framebuffer[0] == 0u) {
        fprintf(stderr,
                "FAIL: DM2 DOS INTRO.MVE did not hand off to SKULL's real menu "
                "(complete=%d active=%d rejected=%d failure=%d menu=%d pixel0=%u)\n",
                view.dm2DosMveIntroComplete, view.dm2DosMveIntroActive,
                view.dm2DosMveIntroRejected, view.dm2DosMveFailureCode,
                view.dm2State.startup_menu_active,
                (unsigned int)framebuffer[0]);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (argc == 2 && strcmp(argv[1], "--poison-resume-only") == 0) {
        int poison_ok = dos_poison_resume_candidate_check(
            &view, archive, framebuffer, 0);
        M11_GameView_Shutdown(&view);
        if (!poison_ok) return 1;
        M11_GameView_Init(&view);
        if (!M11_GameView_Start(&view, &spec)) {
            fputs("FAIL: second retail DOS launch for poison-positive case failed\n",
                  stderr);
            return 1;
        }
        view.bootProbeFastForward = 1;
        for (draw_count = 0; draw_count < 220 &&
                             !view.dm2DosMveIntroComplete; ++draw_count) {
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH,
                              M11_FB_HEIGHT);
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!view.dm2DosMveIntroComplete ||
            !view.dm2State.startup_menu_active) {
            fputs("FAIL: second retail DOS launch did not reach SKULL menu\n",
                  stderr);
            poison_ok = 0;
        } else {
            poison_ok = dos_poison_resume_candidate_check(
                &view, archive, framebuffer, 1);
        }
        M11_GameView_Shutdown(&view);
        return poison_ok ? 0 : 1;
    }
    if (argc == 2 && strcmp(argv[1], "--wall-generator-real-media-only") == 0) {
        int ok = dos_wall_generator_real_media_check(&view, archive);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 &&
        strcmp(argv[1], "--spell-flask-failure-real-media-only") == 0) {
        int ok = dos_spell_flask_failure_view_check(
            &view, archive, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 && strcmp(argv[1], "--ornate-sound-real-media-only") == 0) {
        int ok = dos_ornate_sound_real_media_check(&view, archive);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 && strcmp(argv[1], "--unnamed-save-items-real-media-only") == 0) {
        int ok = dos_unnamed_save_items_real_media_check(&view, archive, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if ((argc == 2 && strcmp(argv[1], "--push-pull-real-media-only") == 0) ||
        (argc == 3 &&
         (strcmp(argv[1], "--push-pull-real-media-arrow") == 0 ||
          strcmp(argv[1], "--push-pull-real-media-pull-arrow") == 0 ||
          strcmp(argv[1], "--push-pull-real-media-blocked-move-arrow") == 0 ||
          strcmp(argv[1], "--push-pull-real-media-speed-aura") == 0 ||
          strcmp(argv[1], "--push-pull-real-media-failed-lift") == 0 ||
          strcmp(argv[1], "--push-pull-real-media-blocked-arrow") == 0 ||
          strcmp(argv[1], "--push-pull-real-media-stale-pose") == 0))) {
        int push_pull_arrow = 1;
        int failed_lift_fixture = argc == 3 &&
            strcmp(argv[1], "--push-pull-real-media-failed-lift") == 0;
        int speed_aura_fixture = argc == 3 &&
            strcmp(argv[1], "--push-pull-real-media-speed-aura") == 0;
        int expect_move_blocked = argc == 3 &&
            strcmp(argv[1], "--push-pull-real-media-blocked-move-arrow") == 0;
        int pull_fixture = argc == 3 &&
            (strcmp(argv[1], "--push-pull-real-media-pull-arrow") == 0 ||
             expect_move_blocked);
        int push_pull_expect_blocked = 0;
        int push_pull_stale_pose = argc == 3 &&
            strcmp(argv[1], "--push-pull-real-media-stale-pose") == 0;
        int arrow_argument = argc == 3 &&
            strcmp(argv[1], "--push-pull-real-media-blocked-arrow") == 0;
        if (!(argc == 3 &&
              (strcmp(argv[1], "--push-pull-real-media-arrow") == 0 ||
               pull_fixture || failed_lift_fixture || speed_aura_fixture ||
               arrow_argument ||
               push_pull_stale_pose)) &&
            !(argc == 2 &&
              strcmp(argv[1], "--push-pull-real-media-only") == 0))
            return 2;
        if (argc == 3) {
            char *end = NULL;
            long parsed = strtol(argv[2], &end, 10);
            if (!end || *end != '\0' || parsed < 0 || parsed >= 6) {
                fprintf(stderr, "invalid push/pull arrow argument: %s\n", argv[2]);
                M11_GameView_Shutdown(&view);
                return 2;
            }
            push_pull_arrow = (int)parsed;
            push_pull_expect_blocked = arrow_argument;
        }
        fputs("push/pull test mode entered\n", stderr);
        int push_pull_ok = dos_push_pull_real_media_check(
            &view, archive, framebuffer, push_pull_arrow,
            push_pull_expect_blocked, push_pull_stale_pose, pull_fixture,
            expect_move_blocked, failed_lift_fixture, speed_aura_fixture);
        fprintf(stderr, "push/pull test mode returned %d\n", push_pull_ok);
        M11_GameView_Shutdown(&view);
        return push_pull_ok == 77 ? 77 : (push_pull_ok ? 0 : 1);
    }
    memset(&layout, 0, sizeof(layout));
    if (!dm2_v1_boot_startup_menu_pointer_layout(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &layout) ||
        !layout.valid || layout.new_game.w <= 0 || layout.new_game.h <= 0) {
        fputs("FAIL: DM2 DOS real GDAT lacks a New Game rectangle\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    /* Exercise the normal DOS mouse path using the actual 0xD7 rectangle
     * decoded from retail GDAT. M11 must map this source-space click through
     * SKULL's pointer event, not an invented menu row or keyboard shortcut. */
    if (M11_GameView_HandlePointerButton(
            &view,
            layout.new_game.x + layout.new_game.w / 2,
            layout.new_game.y + layout.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        view.dm2State.startup_menu_active || !view.dm2State.level_loaded ||
        view.world.party.championCount < 1) {
        fputs("FAIL: DM2 DOS mouse New Game did not commit the source runtime\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
#if defined(FIRESTAFF_DM2_RUNTIME_TESTING)
    if (argc == 2 &&
        strcmp(argv[1], "--new-game-sleep-pending-push-pull-only") == 0) {
        int ok = dos_new_game_sleep_pending_push_pull_check();
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
#endif
    if (argc == 2 && strcmp(argv[1], "--new-game-light-timer-only") == 0) {
        DM2_V1_CLightM11Receipt before, after;
        DM2_V1_SourceTimer timer = {0};
        int map, x, y, direction;
        DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
        DM2_V1_DungeonData *dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
        int found = 0;
        for (int level = 0; level < dungeon->level_count && !found; ++level) {
            DM2_V1_CLightMapDescriptorReceipt descriptor;
            if (!dm2_v1_dungeon_c_light_map_descriptor_receipt(
                    dungeon, level, &descriptor) || !descriptor.dynamic_light)
                continue;
            for (int ty = 0; ty < dungeon->level_heights[level] && !found; ++ty)
                for (int tx = 0; tx < dungeon->level_widths[level] && !found; ++tx) {
                    if (dm2_v1_dungeon_get_square_type(dungeon, level, tx, ty) != 1)
                        continue;
                    dm2_v1_runtime_set_position(level, tx, ty, 0);
                    found = dm2_v1_runtime_current_c_light_receipt(&before) &&
                            before.dynamic_map;
                    /* One floor per map is sufficient to admit the descriptor. */
                    break;
                }
        }
        if (!found || !dm2_v1_runtime_get_party_pose(&map, &x, &y, &direction)) {
            fputs("FAIL: DOS New Game lacks a dynamic light receipt\n", stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        timer.type = DM2_V1_TIMER_LIGHT;
        timer.value_a = 2;
        timer.ticks_and_map = ((uint32_t)map << 24) |
            (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
             DM2_V1_SOURCE_TIMER_TICK_MASK);
        if (dm2_v1_runtime_allocate_source_timer(&timer, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) {
            M11_GameView_Shutdown(&view);
            return 1;
        }
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_current_c_light_receipt(&after) ||
            after.source_state_hash == before.source_state_hash) {
            fputs("FAIL: DOS light timer did not refresh the source light receipt\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: DOS New Game light timer refreshes the source light receipt");
        M11_GameView_Shutdown(&view);
        return 0;
    }
    if (!dos_teleporter_local_palette_light_check(
            (DM2_V1_BootProfile *)view.dm2BootProfile)) {
        fputs("FAIL: DOS teleporter local palette did not follow c_light\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    for (unsigned distance = 1u; distance <= 4u; ++distance)
        if (!dos_wall_ornament_local_palette_light_check(
                (DM2_V1_BootProfile *)view.dm2BootProfile, 1, 91u, distance) ||
            !dos_wall_ornament_local_palette_light_check(
                (DM2_V1_BootProfile *)view.dm2BootProfile, 5, 91u, distance) ||
            !dos_wall_ornament_local_palette_light_check(
                (DM2_V1_BootProfile *)view.dm2BootProfile, 1, 5u, distance) ||
            !dos_wall_ornament_local_palette_light_check(
                (DM2_V1_BootProfile *)view.dm2BootProfile, 5, 5u, distance)) {
            fprintf(stderr, "FAIL: DOS wall ornament palette at distance %u\n",
                    distance);
            M11_GameView_Shutdown(&view);
            return 1;
        }
#ifdef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
    if (argc == 2 && strcmp(argv[1], "--v2-live-door-motion-only") == 0) {
        int ok = dos_new_game_v2_live_door_check(&view) &&
            dos_new_game_v2_far_door_images_check(&view) &&
            dos_live_door_motion_check(&view, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 && (strcmp(argv[1], "--v2-live-creature-scene-only") == 0 ||
                      strcmp(argv[1], "--v2-live-creature-gpu-only") == 0 ||
                      strcmp(argv[1], "--v2-live-door-creature-gpu-only") == 0)) {
        int ok = strcmp(argv[1], "--v2-live-door-creature-gpu-only") == 0
            ? dos_live_door_creature_check(&view, framebuffer)
            : dos_live_creature_scene_check(&view, framebuffer,
                strcmp(argv[1], "--v2-live-creature-gpu-only") == 0);
        M11_GameView_Shutdown(&view);
        return ok == 77 ? 77 : ok ? 0 : 1;
    }
#endif
    if (argc == 2 && strcmp(argv[1], "--outdoor-map41-frame-only") == 0) {
        int ok = dos_outdoor_map41_frame_check(&view, framebuffer);
        if (!ok) fputs("FAIL: DOS map-41 outdoor GDAT frame was rejected\n",
                       stderr);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 &&
        strcmp(argv[1], "--new-game-push-pull-target-only") == 0) {
        int ok = dos_new_game_push_pull_target_check(&view, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 &&
        strcmp(argv[1], "--new-game-action-hand-click-only") == 0) {
        int ok = dos_new_game_action_hand_click_check(&view, framebuffer);
        if (!ok) fputs("FAIL: DOS action-hand click did not redraw the right panel\n",
                       stderr);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 &&
        strcmp(argv[1], "--v2-live-wall-batch-bench-only") == 0) {
        int ok = dos_new_game_v2_wall_batch_benchmark(&view, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 &&
        (strcmp(argv[1], "--v2-live-wall-batch-only") == 0 ||
         strcmp(argv[1], "--v2-live-wall-batch-gpu-only") == 0)) {
        int sample_gpu = strcmp(argv[1],
            "--v2-live-wall-batch-gpu-only") == 0;
#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
        if (sample_gpu) {
            M11_GameView_Shutdown(&view);
            return 77;
        }
#endif
        int ok = dos_new_game_v2_live_wall_batch_check(
            &view, framebuffer, sample_gpu);
        if (!ok) fputs("FAIL: DOS live wall batch ownership\n", stderr);
        M11_GameView_Shutdown(&view);
        return ok == 77 ? 77 : (ok == 1 ? 0 : 1);
    }
    if (argc == 2 &&
        (strcmp(argv[1], "--v2-live-wall-only") == 0 ||
         strcmp(argv[1], "--v2-live-wall-gpu-only") == 0 ||
         strcmp(argv[1], "--v2-live-wall-sampled-only") == 0 ||
         strcmp(argv[1], "--v2-live-wall-composite-only") == 0)) {
        int sample_gpu = strcmp(argv[1], "--v2-live-wall-composite-only") == 0
            ? 3 : strcmp(argv[1], "--v2-live-wall-sampled-only") == 0
                ? 2 : strcmp(argv[1], "--v2-live-wall-gpu-only") == 0;
#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
        if (sample_gpu) {
            M11_GameView_Shutdown(&view);
            return 77;
        }
#endif
        int ok = dos_new_game_v2_same_frame_wall_material_check(
            &view, framebuffer, sample_gpu);
        if (!ok) fputs("FAIL: mounted DOS wall panel did not reach V2 ownership\n",
                       stderr);
        M11_GameView_Shutdown(&view);
        return ok == 77 ? 77 : (ok == 1 ? 0 : 1);
    }
    if (argc == 2 &&
        (strcmp(argv[1], "--v2-live-door-only") == 0 ||
         strcmp(argv[1], "--v2-live-door-gpu-only") == 0 ||
         strcmp(argv[1], "--v2-live-door-batch-only") == 0)) {
        int sample_gpu = strcmp(argv[1], "--v2-live-door-batch-only") == 0 ? 2 :
            strcmp(argv[1], "--v2-live-door-gpu-only") == 0;
#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_TEST
        if (sample_gpu) {
            M11_GameView_Shutdown(&view);
            return 77;
        }
#endif
        int ok = dos_new_game_v2_live_door_check(&view) &&
            dos_new_game_v2_far_door_images_check(&view);
        if (ok) ok = dos_new_game_v2_same_frame_door_material_check(
            &view, sample_gpu);
        if (!ok) fputs("FAIL: mounted DOS door did not reach V2 live scene\n",
                       stderr);
        else if (ok == 1)
            puts("PASS: authentic DOS door state reaches the V2 live scene");
        M11_GameView_Shutdown(&view);
        return ok == 77 ? 77 : (ok == 1 ? 0 : 1);
    }
    if (argc == 2 && strcmp(argv[1], "--new-game-command4-pull-only") == 0) {
        int ok = dos_new_game_command4_pull_check(&view, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 && strcmp(argv[1], "--new-game-failed-lift-only") == 0) {
        int ok = dos_new_game_failed_lift_check(&view, framebuffer);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (argc == 2 && strcmp(argv[1], "--new-game-framebuffer-reuse") == 0) {
        int ok = dos_new_game_framebuffer_reuse_check(&view);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    {
        const int hero_count = dm2_v1_runtime_get_champion_count();
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        if (hero_count < 1 || hero_count > DM2_MAX_HEROES ||
            !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
            hero.cur_hp < 0 || hero.cur_hp > hero.max_hp ||
            hero.name1[0] == '\0' || hero.name2[0] == '\0') {
            fputs("FAIL: DM2 DOS source hero HP/identity receipt is incomplete\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        printf("PASS: DM2 DOS source hero receipt has identity and HP %d/%d\n",
               hero.cur_hp, hero.max_hp);
    }
    if (!dm2_v1_dungeon_input_owner_init(
            &input_owner,
            ((DM2_V1_BootProfile *)view.dm2BootProfile)->graphics_md5)) {
        fputs("FAIL: authentic PC-English dungeon input owner was not admitted\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    for (int slot = 0; slot < 6; ++slot) {
        const int x = 231 + (slot % 3) * 30 + 13;
        const int y = 57 + (slot / 3) * 35 + 15;
        memset(&input_receipt, 0, sizeof(input_receipt));
        if (!dm2_v1_dungeon_input_owner_route_pc_view(
                &input_owner, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                NULL, NULL, &input_receipt) ||
            !input_receipt.accepted ||
            input_receipt.event_index != (uint16_t)(228 + slot)) {
            fprintf(stderr,
                    "FAIL: PC-English moneybox slot %d did not retain its source event/rectangle (accepted=%d event=%u at %d,%d)\n",
                    slot, input_receipt.accepted, input_receipt.event_index,
                    x, y);
            M11_GameView_Shutdown(&view);
            return 1;
        }
    }
    puts("PASS: authentic PC-English moneybox hitboxes dispatch source events 228-233");
    {
        int initial_dir = dm2_v1_runtime_get_party_dir();
        for (int event = 1; event <= 2; ++event) {
            int clicked = 0;
            for (int y = 120; y < 200 && !clicked; ++y) {
                for (int x = 230; x < 320 && !clicked; ++x) {
                    DM2_V1_DungeonInputReceipt route;
                    if (dm2_v1_dungeon_input_owner_route_pc_view(
                            &input_owner, DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT,
                            (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                            NULL, NULL, &route) && route.event_index == event) {
                        clicked = M11_GameView_HandlePointerButton(
                            &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                            M11_GAME_INPUT_REDRAW;
                    }
                }
            }
            if (!clicked || dm2_v1_runtime_get_party_dir() !=
                    ((initial_dir + (event == 1 ? 3 : 0)) & 3)) {
                fputs("FAIL: DM2 DOS source turn arrow did not rotate the party\n", stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
        }
        puts("PASS: DM2 DOS source turn arrows rotate and restore facing");
    }
    /* The source portrait view has a conditional return rectangle over
     * the first champion. A left click must reach the portrait selection
     * rather than the return rectangle, and a second click closes it. */
    {
        DM2_V1_DungeonInputReceipt portrait;
        if (!dm2_v1_dungeon_input_owner_route_pc_view(
                &input_owner, DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT,
                1, 1, DM1_V1_MOUSE_MASK_LEFT_PC34, NULL, NULL, &portrait) ||
            portrait.event_index != 7u ||
            M11_GameView_HandlePointerButton(&view, 1, 1,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != 0) {
            fputs("FAIL: DM2 DOS portrait status selection\n", stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!view.inventoryPanelActive ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != 0 ||
            M11_GameView_HandlePointerButton(&view, 1, 1,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != -1) {
            fputs("FAIL: DM2 DOS portrait status selection/toggle\n", stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
    }
    puts("PASS: DM2 DOS portrait status selection and close");

    {
        static const int formation_x[4] = { 263, 285, 285, 263 };
        static const int formation_y[4] = {  72,  72,  94,  94 };
        DM2_V1_RuntimeSourceHeroStateReceipt hero_before;
        DM2_V1_RuntimeSourceHeroStateReceipt hero_after;
        int facing = dm2_v1_runtime_get_party_dir();
        int hero_count = dm2_v1_runtime_get_champion_count();
        int source_relative;
        int target_relative = -1;
        int hero_index = -1;
        int slot;
        DM2_V1_InterfaceRect dragged_figure_rect;
        uint8_t figure_before[17 * 17];

        for (int i = 0; i < hero_count && i < DM2_MAX_HEROES; ++i) {
            DM2_V1_RuntimeSourceHeroStateReceipt candidate;
            if (dm2_v1_runtime_get_source_hero_state((uint8_t)i,
                                                       &candidate) &&
                candidate.cur_hp > 0) {
                hero_index = i;
                hero_before = candidate;
                break;
            }
        }
        if (hero_index < 0 || facing < 0 || facing > 3) {
            fputs("FAIL: DM2 DOS formation has no live source champion/facing\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        source_relative = (hero_before.party_position - facing) & 3;
        for (slot = 1; slot <= 4; ++slot) {
            int candidate_relative = (source_relative + slot) & 3;
            int candidate_absolute = (candidate_relative + facing) & 3;
            int occupied = 0;
            for (int i = 0; i < hero_count && i < DM2_MAX_HEROES; ++i) {
                DM2_V1_RuntimeSourceHeroStateReceipt candidate;
                if (dm2_v1_runtime_get_source_hero_state((uint8_t)i,
                                                           &candidate) &&
                    candidate.cur_hp > 0 &&
                    candidate.party_position == candidate_absolute) {
                    occupied = 1;
                    break;
                }
            }
            if (!occupied) {
                target_relative = candidate_relative;
                break;
            }
        }
        if (target_relative < 0) {
            fputs("FAIL: DM2 DOS formation has no empty destination slot\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                (DM2_V1_BootProfile *)view.dm2BootProfile,
                (uint16_t)(0x53u + source_relative), 17, 17,
                &dragged_figure_rect) || dragged_figure_rect.w != 17 ||
            dragged_figure_rect.h != 17) {
            fputs("FAIL: DOS formation figure rectangle is unavailable\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        for (int y = 0; y < 17; ++y)
            memcpy(figure_before + y * 17,
                framebuffer + (dragged_figure_rect.y + y) * M11_FB_WIDTH +
                    dragged_figure_rect.x, 17u);
        if (M11_GameView_HandlePointerButton(
                &view, formation_x[source_relative],
                formation_y[source_relative], DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)hero_index,
                                                   &hero_after) ||
            hero_after.party_position != hero_before.party_position) {
            fputs("FAIL: first retail formation click changed the party position\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        {
            DM2_V1_HudPartyState drag_party;
            int changed = 0;
            M11_GameView_Draw(&view, framebuffer,
                              M11_FB_WIDTH, M11_FB_HEIGHT);
            if (!dm2_v1_runtime_last_hud_party_state(&drag_party) ||
                !drag_party.dos_drag_position_source_bound ||
                drag_party.dos_drag_position != source_relative + 1) {
                fprintf(stderr,
                    "FAIL: DOS formation drag position is not source-bound (route=%d bound=%d pos=%u expected=%d)\n",
                    drag_party.dos_squad_route_valid,
                    drag_party.dos_drag_position_source_bound,
                    drag_party.dos_drag_position, source_relative + 1);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            for (int y = 0; y < 17; ++y)
                for (int x = 0; x < 17; ++x)
                    changed += figure_before[y * 17 + x] !=
                        framebuffer[(dragged_figure_rect.y + y) *
                            M11_FB_WIDTH + dragged_figure_rect.x + x];
            if (changed < 50) {
                fprintf(stderr,
                    "FAIL: DOS dragged squad figure still occupies its slot (%d changed pixels)\n",
                    changed);
                M11_GameView_Shutdown(&view);
                return 1;
            }
        }
        if (M11_GameView_HandlePointerButtonRelease(
                &view, formation_x[target_relative],
                formation_y[target_relative], DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)hero_index,
                                                   &hero_after) ||
            hero_after.party_position != hero_before.party_position ||
            hero_after.absolute_direction != hero_before.absolute_direction ||
            M11_GameView_HandlePointerButton(
                &view, formation_x[target_relative],
                formation_y[target_relative], DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)hero_index,
                                                   &hero_after) ||
            hero_after.party_position != hero_before.party_position) {
            fputs("FAIL: DM2 recompute event moved or reoriented the pending champion\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (M11_GameView_HandlePointerButton(
                &view, formation_x[source_relative],
                formation_y[source_relative], DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)hero_index,
                                                   &hero_after) ||
            hero_after.party_position != hero_before.party_position) {
            fputs("FAIL: formation drag did not restart after source recompute\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (M11_GameView_HandlePointerButton(
                &view, formation_x[target_relative],
                formation_y[target_relative], DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_REDRAW ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)hero_index,
                                                   &hero_after) ||
            hero_after.party_position != ((target_relative + facing) & 3)) {
            fputs("FAIL: retail DM2 formation clicks did not move the source champion\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: DM2 DOS formation pickup, recompute, and empty-slot drop use retail hitboxes");
        /* The first recruited champion remains leader after a formation
         * move. Resolve the leader's new absolute position through the
         * facing-relative source route, and reject empty positions. */
        if (dm2_v1_runtime_select_leader_at_position(
                (hero_after.party_position - facing) & 3) ||
            dm2_v1_runtime_select_leader_at_position(-1) ||
            dm2_v1_runtime_select_leader_at_position(4)) {
            fputs("FAIL: DM2 leader selection accepted the current leader or an invalid position\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
    }
    memset(&runtime, 0, sizeof(runtime));
    if (!dm2_v1_runtime_weather_chain_started() ||
        !dm2_v1_boot_runtime_capture(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &runtime) ||
        !runtime.runtime_ready || runtime.current_level != 0 ||
        runtime.outdoor) {
        fputs("FAIL: DM2 DOS New Game did not retain map-0 indoor scene ownership\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.dm2LastRuntimeFrameAccepted ||
        !view.dm2LastRuntimeRealAssetsReady ||
        !view.dm2LastRuntimeNoCoreFallbacks ||
        view.dm2LastRuntimeFallbackDrawCount != 0) {
        fprintf(stderr,
                "FAIL: DM2 DOS map-0 indoor frame was not admitted "
                "(accepted=%d real=%d noFallbacks=%d fallbackDraws=%d)\n",
                view.dm2LastRuntimeFrameAccepted,
                view.dm2LastRuntimeRealAssetsReady,
                view.dm2LastRuntimeNoCoreFallbacks,
                view.dm2LastRuntimeFallbackDrawCount);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_squad_backdrop_matches_source(
            (DM2_V1_BootProfile *)view.dm2BootProfile, 0, framebuffer)) {
        fputs("FAIL: DOS New Game F5 squad backdrop does not match GDAT\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_squad_aura_assets_match_source(
            (DM2_V1_BootProfile *)view.dm2BootProfile)) {
        fputs("FAIL: DOS squad aura source material or clipping differs\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_squad_figures_match_source(
            (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer)) {
        fputs("FAIL: DOS New Game squad figures differ from source GDAT\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_squad_icons_match_source(
            (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer)) {
        fputs("FAIL: DOS New Game spell/leader icons differ from source GDAT\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_new_game_empty_hands_match_retail_gdat(
            (DM2_V1_BootProfile *)view.dm2BootProfile, framebuffer)) {
        fputs("FAIL: DOS New Game empty-hand icons differ from source GDAT\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_sleep_squad_overlay_matches_source(&view, framebuffer)) {
        fputs("FAIL: DOS sleeping squad overlay differs from source\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_sleep_wake_pointer_route(&view, framebuffer)) {
        fputs("FAIL: DOS CHARSHEET sleep/wake pointer route differs from source\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!dos_status_pane_runtime_geometry_check(
            (DM2_V1_BootProfile *)view.dm2BootProfile)) {
        fputs("FAIL: DM2 DOS runtime status pane does not use its full RAW4 rectangle\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    {
        DM2_V1_RuntimeFrameOwnershipReceipt before_ownership;
        DM2_V1_RuntimeFrameOwnershipReceipt after_ownership;
        uint8_t before_frame[sizeof(framebuffer)];
        int changed_text_pixels = 0;
        if (!dm2_v1_runtime_last_frame_ownership(&before_ownership)) {
            fputs("FAIL: DM2 DOS status text lacks prior frame ownership\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        memcpy(before_frame, framebuffer, sizeof(before_frame));
        if (!dos_click_source_event(&view, &input_owner, 7u, 0) ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != 0) {
            fputs("FAIL: authentic DM2 DOS status selection did not choose hero 0\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!view.dm2LastRuntimeFrameAccepted ||
            !dm2_v1_runtime_last_frame_ownership(&after_ownership) ||
            after_ownership.gdat_interface_font_consumed <
                before_ownership.gdat_interface_font_consumed + 21) {
            fputs("FAIL: selected DM2 DOS status panel did not draw all three source stat strings\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        for (int y = 112; y < 132; ++y)
            for (int x = 55; x < 96; ++x)
                changed_text_pixels += before_frame[y * M11_FB_WIDTH + x] !=
                    framebuffer[y * M11_FB_WIDTH + x];
        if (changed_text_pixels == 0) {
            fputs("FAIL: selected DM2 DOS source stat text changed no RAW4 placement pixels\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (M11_GameView_HandlePointerButton(&view, 209, 44,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            view.inventoryPanelActive ||
            dm2_v1_runtime_get_inventory_eye_champion_index() != -1) {
            fputs("FAIL: DOS status pane return control did not close inventory\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: selected DOS status pane draws HP/stamina/mana with source RAW4 and RAW7 metrics");
    }
    if (!dos_new_game_spell_input(&view, &input_owner)) {
        fputs("FAIL: new-game DOS spell panel input\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    {
        DM2_V1_BootProfile *profile =
            (DM2_V1_BootProfile *)view.dm2BootProfile;
        const DM2_V1_AssetLoader *loader =
            dm2_v1_boot_asset_loader(profile);
        DM2_V1_InventoryPanelSurveyFrameReceipt frame;
        DM2_V1_GdatRaw4BlitPlacement placement;
        DM2_V1_InterfaceRect viewport;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *pixels = NULL;
        int width = 0;
        int height = 0;
        int exact_pixels = 1;
        DM2_DosFoodSquareScan square_scan;
        uint8_t *inventory_overlay_mask =
            (uint8_t *)calloc(1u, sizeof(framebuffer));
        uint8_t *prior_inventory_frame =
            (uint8_t *)malloc(sizeof(framebuffer));

        memset(&frame, 0, sizeof(frame));
        memset(&placement, 0, sizeof(placement));
        if (!loader || !inventory_overlay_mask || !prior_inventory_frame ||
            !dm2_v1_inventory_panel_survey_frame_receipt(loader, &frame) ||
            !frame.valid ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(
                profile, 5u, 224, 136, &viewport) ||
            !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                loader, frame.expanded_rect_index, frame.decoded_width,
                frame.decoded_height, &placement) ||
            !(pixels = dm2_v1_asset_load_image_field(
                  loader, DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 1,
                  &width, &height, &format)) ||
            width != frame.decoded_width || height != frame.decoded_height ||
            format != frame.format) {
            dm2_v1_asset_free_pixels(pixels);
            free(inventory_overlay_mask);
            free(prior_inventory_frame);
            fputs("FAIL: DM2 DOS source CHARSHEET inventory frame did not open\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        memcpy(prior_inventory_frame, framebuffer, sizeof(framebuffer));
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                M11_GAME_INPUT_REDRAW || !view.inventoryPanelActive) {
            dm2_v1_asset_free_pixels(pixels);
            free(inventory_overlay_mask);
            free(prior_inventory_frame);
            fputs("FAIL: DM2 DOS source CHARSHEET inventory frame did not open\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!dos_inventory_status_pixels_check(
                profile, loader, framebuffer, inventory_overlay_mask,
                prior_inventory_frame, pixels, width, &placement, &frame)) {
            fputs("FAIL: DM2 DOS food/water labels or bars differ from live GDAT/RAW4 state\n",
                  stderr);
            dm2_v1_asset_free_pixels(pixels);
            free(inventory_overlay_mask);
            free(prior_inventory_frame);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: DM2 DOS food/water labels, transparent underlay, and scaled bars match live GDAT/RAW4");
        if (!dos_inventory_eye_hold_check(&view, profile, loader, framebuffer,
                                          inventory_overlay_mask)) {
            fputs("FAIL: DM2 DOS eye hold or original active image mismatch\n", stderr);
            dm2_v1_asset_free_pixels(pixels);
            free(inventory_overlay_mask);
            free(prior_inventory_frame);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: DM2 DOS eye press/release and active GDAT image");
        for (int row = 0; exact_pixels && row < placement.destination.h; ++row) {
            for (int column = 0; column < placement.destination.w; ++column) {
                const uint8_t index = pixels[
                    (size_t)(placement.source_y + row) * (size_t)width +
                    (size_t)(placement.source_x + column)];
                const uint8_t expected = frame.palette16[index & 0x0fu];
                const size_t offset =
                    (size_t)(viewport.y + placement.destination.y + row) * M11_FB_WIDTH +
                    (size_t)(viewport.x + placement.destination.x + column);
                if (offset >= sizeof(framebuffer)) {
                    exact_pixels = 0;
                    break;
                }
                if (inventory_overlay_mask[offset]) continue;
                if (framebuffer[offset] != expected) {
                    fprintf(stderr, "DM2 inventory frame mismatch at %d,%d: got=%u expected=%u\n",
                            viewport.x + placement.destination.x + column,
                            viewport.y + placement.destination.y + row,
                            framebuffer[offset], expected);
                    exact_pixels = 0;
                    break;
                }
            }
        }
        dm2_v1_asset_free_pixels(pixels);
        free(inventory_overlay_mask);
        free(prior_inventory_frame);
        M11_GameInputResult close_result = M11_GameView_HandleInput(
            &view, M12_MENU_INPUT_BACK);
        if (!exact_pixels || close_result != M11_GAME_INPUT_REDRAW ||
            view.inventoryPanelActive) {
            fprintf(stderr, "DM2 inventory close result=%d active=%d\n",
                    close_result, view.inventoryPanelActive);
            fputs("FAIL: DM2 DOS CHARSHEET pixels or close route differ from retail GDAT\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: DM2 DOS inventory draws the exact clipped retail CHARSHEET frame and closes");
        /* Identify source food records independently of the current inventory
         * so missing candidates are recorded as a skip, not a false pass. */
        memset(&square_scan, 0, sizeof(square_scan));
        if (dos_scan_food_on_source_squares(profile, &square_scan) < 0) {
            fputs("FAIL: could not scan admitted DM2 DOS square records for food\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        {
            const DM2_V1_DungeonData *source_dungeon =
                (const DM2_V1_DungeonData *)profile->dungeon_data;
            if (!square_scan.map0_food_object ||
                !square_scan.map0_water_object ||
                dm2_v1_dungeon_get_tile_raw(source_dungeon, 0,
                    square_scan.map0_food_x, square_scan.map0_food_y) != 16 ||
                dm2_v1_dungeon_c_map_is_tile_passage(source_dungeon, 0,
                    square_scan.map0_food_x, square_scan.map0_food_y) ||
                dm2_v1_dungeon_get_tile_raw(source_dungeon, 0,
                    square_scan.map0_water_x, square_scan.map0_water_y) != 16 ||
                dm2_v1_dungeon_c_map_is_tile_passage(source_dungeon, 0,
                    square_scan.map0_water_x, square_scan.map0_water_y)) {
                fputs("FAIL: original map-0 food/water square ownership changed\n",
                      stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            puts("PASS: original map-0 food and water fixtures belong to non-passable wall squares");
        }
        if (!dos_resume_food_consume_input(&view, profile)) {
            fputs("FAIL: new-game DM2 DOS mouth event rejected active-hand food\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_new_game_pickup_and_eat(&view, profile, framebuffer)) {
            fputs("FAIL: new-game DM2 DOS visible food pickup-to-mouth path\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_new_game_water_mouth_input(&view, profile, &square_scan)) {
            fputs("FAIL: new-game DM2 DOS mouth event rejected staged source water\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: DM2 DOS real-GDAT mouse New Game admits map-0 indoor runtime");
    if (argc == 2 && strcmp(argv[1], "--new-game-input-only") == 0) {
        return 0;
    }

    /* A retail title RESUME click enters SELECT_LOAD_GAME, whose selected
     * numbered slot must reach the same source GAME_LOAD owner as --save.
     * Use the original SKSAVE0.DAT member in-place from the DOS ZIP. */
    {
        DM2_SKSaveCorpusReceipt corpus;
        DM2_V1_BootProfile *profile;
        char save_root[1024];
        int save_root_len;

        save_root_len = snprintf(save_root, sizeof(save_root), "%s::data",
                                 archive);
        if (save_root_len < 0 || (size_t)save_root_len >= sizeof(save_root)) {
            fputs("FAIL: DM2 DOS archive path is too long for source save root\n",
                  stderr);
            return 1;
        }
        memset(&spec, 0, sizeof(spec));
        spec.gameId = "dm2";
        spec.sourceId = "dm2";
        spec.title = "DUNGEON MASTER II";
        spec.dataDir = archive;
        spec.launcherOptionsBound = 1;
        spec.presentationWidth = M11_FB_WIDTH;
        spec.presentationHeight = M11_FB_HEIGHT;
        spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
        M11_GameView_Init(&view);
        if (!M11_GameView_Start(&view, &spec)) {
            fputs("FAIL: DM2 DOS retail archive could not enter title for RESUME test\n",
                  stderr);
            return 1;
        }
        view.bootProbeFastForward = 1;
        for (draw_count = 0; draw_count < 220 &&
                             !view.dm2DosMveIntroComplete; ++draw_count) {
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer,
                              M11_FB_WIDTH, M11_FB_HEIGHT);
        }
        profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
        if (!profile || !view.dm2State.startup_menu_active ||
            !dm2_v1_sksave_corpus_scan_ordered(save_root, 0, &corpus) ||
            (corpus.valid_slot_mask & 1u) == 0u ||
            !dm2_v1_boot_startup_menu_pointer_layout(profile, &layout) ||
            !layout.valid || layout.resume_game.w <= 0 ||
            layout.resume_game.h <= 0) {
            fputs("FAIL: authentic DM2 DOS save slot 0 or title RESUME hitbox was not admitted\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        dm2_v1_boot_set_save_root(profile, save_root);
        snprintf(view.dm2State.startup_save_root,
                 sizeof(view.dm2State.startup_save_root), "%s", save_root);
        view.dm2State.startup_resume_available = 0;
        view.dm2State.startup_slot_mask = corpus.valid_slot_mask;
        if (M11_GameView_HandlePointerButton(
                &view,
                layout.resume_game.x + layout.resume_game.w / 2,
                layout.resume_game.y + layout.resume_game.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            !view.dm2StartupSaveSelectActive ||
            !M11_GameView_IsDialogOverlayActive(&view)) {
            fputs("FAIL: authentic DM2 DOS title RESUME did not open numbered slot selection\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
                M11_GAME_INPUT_REDRAW ||
            view.dm2StartupSaveSelectActive ||
            M11_GameView_IsDialogOverlayActive(&view) ||
            view.dm2State.startup_menu_active ||
            !view.dm2State.level_loaded ||
            view.dm2State.party_x != 15 || view.dm2State.party_y != 2 ||
            view.dm2State.party_dir != 3 ||
            view.world.party.mapIndex != 11) {
            fprintf(stderr,
                    "FAIL: selecting authentic DM2 DOS SKSAVE0.DAT did not restore its source pose (menu=%d loaded=%d map=%d party=%d,%d dir=%d)\n",
                    view.dm2State.startup_menu_active,
                    view.dm2State.level_loaded,
                    view.world.party.mapIndex,
                    view.dm2State.party_x,
                    view.dm2State.party_y,
                    view.dm2State.party_dir);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!dos_squad_hand_items_match_retail_gdat(profile, framebuffer)) {
            fputs("FAIL: resumed DM2 DOS squad hand item icons differ from retail GDAT\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_squad_backdrop_matches_source(profile, 11, framebuffer)) {
            fputs("FAIL: resumed DOS F5 squad backdrop does not match GDAT\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_squad_figures_match_source(profile, framebuffer)) {
            fputs("FAIL: resumed DOS squad figures differ from source GDAT\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_squad_icons_match_source(profile, framebuffer)) {
            fputs("FAIL: resumed DOS spell/leader icons differ from source GDAT\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (M11_GameView_HandleInput(
                &view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                M11_GAME_INPUT_REDRAW || !view.inventoryPanelActive) {
            fputs("FAIL: resumed DM2 DOS inventory panel did not open\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!dos_inventory_icons_match_retail_gdat(profile, framebuffer, 1)) {
            fputs("FAIL: resumed DM2 DOS inventory GDAT icons differ from source slots\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_inventory_item_click_roundtrip(&view, profile, framebuffer)) {
            fputs("FAIL: resumed DM2 DOS inventory source click transaction failed\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        M11_GameView_Shutdown(&view);
        puts("PASS: DM2 DOS title RESUME selects and restores authentic SKSAVE0.DAT");
    }
    /* A retail archive with four populated slots exposes them in one
     * source-geometry list. Navigate to numbered slot 3, then restore it. */
    {
        DM2_SKSaveCorpusReceipt corpus;
        DM2_V1_BootProfile *profile;
        DM2_V1_DialogueOpenPanelHostCommand save_panel;
        DM2_V1_StartupMenuPointerLayout resume_layout;
        char save_root[1024];

        if (snprintf(save_root, sizeof(save_root), "%s::data", archive) < 0 ||
            !dm2_v1_sksave_corpus_scan_ordered(save_root, 0, &corpus) ||
            (corpus.valid_slot_mask & 0x0fu) != 0x0fu) {
            fputs("FAIL: authentic DM2 DOS SKSAVE0-3 slots were not all admitted\n",
                  stderr);
            return 1;
        }
        memset(&spec, 0, sizeof(spec));
        spec.gameId = "dm2";
        spec.sourceId = "dm2";
        spec.title = "DUNGEON MASTER II";
        spec.dataDir = archive;
        spec.launcherOptionsBound = 1;
        spec.presentationWidth = M11_FB_WIDTH;
        spec.presentationHeight = M11_FB_HEIGHT;
        spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
        M11_GameView_Init(&view);
        if (!M11_GameView_Start(&view, &spec)) {
            fputs("FAIL: DM2 DOS archive could not start second source RESUME check\n",
                  stderr);
            return 1;
        }
        view.bootProbeFastForward = 1;
        for (draw_count = 0; draw_count < 220 &&
                             !view.dm2DosMveIntroComplete; ++draw_count) {
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer,
                              M11_FB_WIDTH, M11_FB_HEIGHT);
        }
        profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
        memset(&resume_layout, 0, sizeof(resume_layout));
        if (!profile || !dm2_v1_boot_startup_menu_pointer_layout(
                            profile, &resume_layout) || !resume_layout.valid ||
            !dm2_v1_boot_dialogue_open_panel_host_command(profile,
                                                          &save_panel)) {
            fputs("FAIL: second DM2 DOS RESUME did not admit its source hitbox\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        dm2_v1_boot_set_save_root(profile, save_root);
        snprintf(view.dm2State.startup_save_root,
                 sizeof(view.dm2State.startup_save_root), "%s", save_root);
        view.dm2State.startup_slot_mask = corpus.valid_slot_mask;
        if (M11_GameView_HandlePointerButton(
                &view,
                resume_layout.resume_game.x + resume_layout.resume_game.w / 2,
                resume_layout.resume_game.y + resume_layout.resume_game.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            !view.dm2StartupSaveSelectActive ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) !=
                M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) !=
                M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) !=
                M11_GAME_INPUT_REDRAW ||
            M11_GameView_GetDialogSelectedChoice(&view) != 4 ||
            view.dialogChoiceCount !=
                (int)view.dm2StartupSaveSelectVisibleCount + 1 ||
            M11_GameView_HandlePointerButton(
                &view, save_panel.save_list_rect.x + 1,
                save_panel.save_list_rect.y + 4 + 7 * 3,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_GetDialogSelectedChoice(&view) != 4 ||
            view.dm2StartupSaveSelectSelectedRow != 3 ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
                M11_GAME_INPUT_REDRAW ||
            view.dm2StartupSaveSelectActive ||
            view.dm2State.startup_menu_active ||
            !view.dm2State.level_loaded || view.world.party.mapIndex != 8 ||
            view.dm2State.party_x != 8 || view.dm2State.party_y != 21 ||
            view.dm2State.party_dir != 0) {
            fputs("FAIL: DM2 DOS ten-row RESUME selection did not restore authentic SKSAVE3.DAT\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        {
            DM2_V1_HudPartyState before, after;
            int other = -1;
            M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
            if (!dm2_v1_runtime_last_hud_party_state(&before)) {
                fputs("FAIL: resumed DM2 HUD has no party receipt\n", stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            for (int i = 0; i < dm2_v1_runtime_get_champion_count(); ++i) {
                DM2_V1_RuntimeSourceHeroStateReceipt hero;
                if (i != before.leader_index &&
                    dm2_v1_runtime_get_source_hero_state((uint8_t)i, &hero) &&
                    hero.cur_hp > 0) {
                    DM2_V1_DungeonInputOwner owner;
                    int clicked = 0;
                    int relative = (hero.party_position - view.dm2State.party_dir) & 3;
                    other = i;
                    if (!dm2_v1_dungeon_input_owner_init(
                            &owner, profile->graphics_md5)) {
                        M11_GameView_Shutdown(&view);
                        return 1;
                    }
                    for (int y = 0; y < 200 && !clicked; ++y) {
                        for (int x = 0; x < 320 && !clicked; ++x) {
                            DM2_V1_DungeonInputReceipt route;
                            int w2, w3;
                            if (!dm2_v1_dungeon_input_owner_route_pc_view(
                                    &owner, DM2_TOUCH_CLICK_VIEW_DUNGEON_PC34_COMPAT,
                                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                                    NULL, NULL, &route) ||
                                route.event_index != 95u + (unsigned)relative)
                                continue;
                            w2 = route.event_index > 96u ? y - route.source_y :
                                route.source_h + route.source_y - 1 - y;
                            w3 = route.event_index != 96u && route.event_index != 97u ?
                                route.source_x + route.source_w - 1 - x :
                                x - route.source_x;
                            if (w3 <= w2 &&
                                M11_GameView_HandlePointerButton(&view, x, y,
                                    DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW) {
                                clicked = 1;
                            }
                        }
                    }
                    if (!clicked) {
                        fputs("FAIL: resumed DM2 leader triangle did not dispatch\n", stderr);
                        M11_GameView_Shutdown(&view);
                        return 1;
                    }
                    break;
                }
            }
            if (other >= 0) {
                M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
                if (!dm2_v1_runtime_last_hud_party_state(&after) ||
                    after.leader_index != other) {
                    fprintf(stderr, "FAIL: resumed DM2 HUD leader %d, expected %d\n",
                            after.leader_index, other);
                    M11_GameView_Shutdown(&view);
                    return 1;
                }
                puts("PASS: resumed DM2 source formation selects a new HUD leader");
            } else {
                puts("SKIP: resumed DM2 has no second living champion for leader switching");
            }
            {
                DM2_V1_DungeonInputOwner owner;
                int tested = 0;
                if (!dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5)) {
                    M11_GameView_Shutdown(&view);
                    return 1;
                }
                for (int i = 0; i < dm2_v1_runtime_get_champion_count(); ++i) {
                    DM2_V1_RuntimeSourceHeroStateReceipt hero, entered = {0}, recanted = {0};
                    unsigned event;
                    if (!dm2_v1_runtime_get_source_hero_state((uint8_t)i, &hero) ||
                        hero.cur_hp <= 0 || hero.cur_mp < 1 ||
                        hero.rune_count != 0 || hero.hand_cooldown[2] != 0)
                        continue;
                    event = 95u + (unsigned)((hero.party_position -
                                              view.dm2State.party_dir) & 3);
                    int triangle = dos_click_source_event(&view, &owner, event, 1);
                    int opened = view.spellPanelOpen;
                    int rune = triangle && opened &&
                        dos_click_source_event(&view, &owner, 101u, 0);
                    int read_entered = dm2_v1_runtime_get_source_hero_state(
                        (uint8_t)i, &entered);
                    int remove = rune && dos_click_source_event(&view, &owner, 107u, 0);
                    int read_recanted = dm2_v1_runtime_get_source_hero_state(
                        (uint8_t)i, &recanted);
                    if (!triangle || !opened || !rune || !read_entered ||
                        entered.rune_count != 1 || entered.cur_mp >= hero.cur_mp ||
                        !remove || !read_recanted || recanted.rune_count != 0 ||
                        recanted.cur_mp != entered.cur_mp) {
                        fprintf(stderr, "FAIL: DM2 spell click hero=%d event=%u triangle=%d open=%d rune=%d read=%d count=%d mp=%d/%d remove=%d read2=%d count2=%d mp2=%d\n",
                                i, event, triangle, opened, rune, read_entered,
                                entered.rune_count, entered.cur_mp, hero.cur_mp,
                                remove, read_recanted, recanted.rune_count, recanted.cur_mp);
                        M11_GameView_Shutdown(&view);
                        return 1;
                    }
                    /* A lone power rune gets source failure class 0x20,
                     * which clears the rune tail (c_events.cpp:2738-2786). */
                    DM2_V1_RuntimeSourceHeroStateReceipt cast = {0};
                    if (!dos_click_source_event(&view, &owner, 101u, 0) ||
                        !dos_click_source_event(&view, &owner, 108u, 0) ||
                        !dm2_v1_runtime_get_source_hero_state((uint8_t)i, &cast) ||
                        cast.rune_count != 0 || view.spellPanelOpen ||
                        strcmp(view.inspectTitle, "DM2 SPELL REJECTED") != 0 ||
                        !strstr(view.inspectDetail, "0X20")) {
                        fprintf(stderr, "FAIL: DM2 DOS invalid spell state hero=%d count=%u panel=%d title=%s detail=%s\n",
                                i, cast.rune_count, view.spellPanelOpen,
                                view.inspectTitle, view.inspectDetail);
                        M11_GameView_Shutdown(&view);
                        return 1;
                    }
                    puts("PASS: DM2 DOS spell click uses source spell-mode sentinel and clears invalid rune");
                    tested = 1;
                    break;
                }
                puts(tested ? "PASS: DM2 DOS spell clicks debit, recant and dispatch rejected cast" :
                              "SKIP: no eligible champion for DOS spell clicks");
            }
        }
        if (!dos_resume_food_consume_input(&view, profile)) {
            fputs("FAIL: authentic DM2 DOS mouth event did not consume a food item\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (!dos_inventory_other_hand_clicks(&view, profile)) {
            fputs("FAIL: authentic DM2 DOS other-hero hand click transaction failed\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        M11_GameView_Shutdown(&view);
        if (!dos_resume_option_mode_fixture(archive, framebuffer)) {
            fputs("FAIL: DM2 DOS saved option modes did not select source CHARSHEET pixels\n",
                  stderr);
            return 1;
        }
        puts("PASS: DM2 DOS title RESUME pages slots and restores authentic SKSAVE3.DAT");
    }
    for (int slot = 1; slot <= 2; ++slot) {
        if (!dos_resume_slot_food_probe(archive, slot))
            return 1;
    }
    if (!nonpc_title_resume_rejects_dos_saves(
            fmtowns_archive, archive, DM2_PLATFORM_FMTOWNS_JA, "FM Towns") ||
        !nonpc_title_resume_rejects_dos_saves(
            amiga_archive, archive, DM2_PLATFORM_AMIGA_EN, "Amiga")) {
        return 1;
    }
    if (dos_other_hand_transactions == 0u) {
        fputs("FAIL: authentic DM2 DOS SKSAVE0-3 provide no verified other-hero hand click\n",
              stderr);
        return 1;
    }
    if (dos_light_item_transactions == 0u)
        printf("SKIP: no authentic light-source hand transaction was exercised (%u DBSPEC 0x10 inventory candidates found)\n",
               dos_light_item_candidates);
    else
        printf("PASS: %u authentic DM2 DOS light-source hand transactions refresh and restore C_LIGHT state\n",
               dos_light_item_transactions);
    return dos_french_title_enter(getenv("FIRESTAFF_DM2_DOS_FR_ARCHIVE")) ? 0 : 1;
}
