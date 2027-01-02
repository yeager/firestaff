/* Opt-in boot regression for DM2's original Amiga installer.
 *
 * The archive is read through its nested ZIP/ADF/LZX transport in memory.
 * No game member is extracted, copied or materialized on disk. */

#include "dm2_v1_boot.h"
#include "dm2_v1_p41a.h"
#include "dm2_v1_amiga_music.h"
#include <stdint.h>
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_gdat_scene_m11_command.h"
#include "dm2_v1_gdat_wall_m11_command.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_gdat_scene_m11_command.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void expect(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_AMIGA_ROOT");
    DM2_V1_BootProfile profile;
    DM2_V1_AssetLoader graphics_loader;
    DM2_V1_InterfacePalette interface_palette;
    DM2_V1_InterfaceHudLayout hud_layout;
    DM2_V1_GdatImageMetadata floor_metadata;
    DM2_V1_GdatImageMetadata ceiling_metadata;
    DM2_ImageFormat status_pane_format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *status_pane_pixels = NULL;
    int status_pane_width = 0;
    int status_pane_height = 0;
    DM2_V1_GdatSceneM11CommandPlan scene_plan;
    DM2_V1_GdatSceneQueryBlitRectReceipt rect_receipt;
    DM2_V1_BootExpandedRectReceipt rect7_receipt;
    DM2_V1_GdatWallM11CommandPlan wall_plan;
    int floor_metadata_ok;
    int ceiling_metadata_ok;

    if (!root || root[0] == '\0') {
        puts("SKIP: FIRESTAFF_DM2_AMIGA_ROOT is not set");
        return 77;
    }
    dm2_v1_boot_profile_init(&profile);
    expect(dm2_v1_boot_scan_assets(&profile, root) == 0,
           "the original Amiga installer provides a complete DM2 hash pair");
    expect(profile.assets_verified &&
               profile.platform == DM2_PLATFORM_AMIGA_EN &&
               strcmp(profile.version_id, "amiga-en") == 0,
           "boot admits only the verified Amiga release identity");
    expect(profile.graphics_mem && profile.graphics_mem_size == 3493879u &&
               profile.dungeon_mem && profile.dungeon_mem_size == 39411u,
           "boot retains authenticated GRAPHICS.DAT and DUNGEON.DAT in RAM");
    memset(&graphics_loader, 0, sizeof(graphics_loader));
    memset(&floor_metadata, 0, sizeof(floor_metadata));
    memset(&ceiling_metadata, 0, sizeof(ceiling_metadata));
    memset(&hud_layout, 0, sizeof(hud_layout));
    memset(&scene_plan, 0, sizeof(scene_plan));
    memset(&rect_receipt, 0, sizeof(rect_receipt));
    memset(&wall_plan, 0, sizeof(wall_plan));
    expect(dm2_v1_asset_loader_init(&graphics_loader, profile.graphics_mem,
                                    profile.graphics_mem_size) == 0,
           "the authenticated Amiga GRAPHICS.DAT opens through the native GDAT loader");
    if (graphics_loader.loaded) {
        int interface_palette_entry_count = 0;
        int legacy_palette16_entry_count = 0;
        for (uint16_t i = 0; i < graphics_loader.entry_count; ++i) {
            const DM2_V1_GdatEntry *entry = &graphics_loader.entries[i];
            if (entry->cls1 == DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
                entry->cls2 == 0) {
                if (entry->cls3 == DM2_GDAT_ENTRY_TYPE_PAL_IRGB &&
                    entry->cls4 == 0) {
                    ++interface_palette_entry_count;
                }
                if (entry->cls3 == DM2_GDAT_ENTRY_TYPE_PAL_16) {
                    ++legacy_palette16_entry_count;
                }
            }
        }
        expect(interface_palette_entry_count == 1 &&
                   legacy_palette16_entry_count == 0,
               "the authenticated Amiga GDAT exposes its native 16-colour interface palette");
        expect(graphics_loader.gdat_version == 5u && graphics_loader.big_endian,
               "the original Amiga scene is admitted as big-endian GDAT v5");
        status_pane_pixels = dm2_v1_asset_load_image_field(
            &graphics_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, 0,
            &status_pane_width, &status_pane_height, &status_pane_format);
        expect(status_pane_pixels && status_pane_width == 77 &&
                   status_pane_height == 37 &&
                   status_pane_format == DM2_IMG_FMT_IMG3,
               "the original Amiga 3-stat pane composes its IMG3 overlay with the tracked underlay");
        dm2_v1_asset_free_pixels(status_pane_pixels);
        status_pane_pixels = NULL;
        floor_metadata_ok = dm2_v1_asset_load_image_metadata(
                   &graphics_loader, DM2_GDAT_CATEGORY_GRAPHICSSET, 2,
                   DM2_GDAT_GFXSET_FLOOR, &floor_metadata);
        expect(floor_metadata_ok &&
                   floor_metadata.width == 224u && floor_metadata.height == 78u &&
                   floor_metadata.bits_per_pixel == 4u &&
                   floor_metadata.metadata_hash != 0u,
               "Amiga GRAPHICSSET 2 floor metadata uses its C4 header");
        ceiling_metadata_ok = dm2_v1_asset_load_image_metadata(
                   &graphics_loader, DM2_GDAT_CATEGORY_GRAPHICSSET, 2,
                   DM2_GDAT_GFXSET_CEIL, &ceiling_metadata);
        expect(ceiling_metadata_ok &&
                   ceiling_metadata.width == 224u && ceiling_metadata.height == 33u &&
                   ceiling_metadata.bits_per_pixel == 4u &&
                   ceiling_metadata.metadata_hash != 0u,
               "Amiga GRAPHICSSET 2 ceiling metadata uses its C4 header");
        expect(dm2_v1_gdat_scene_query_blit_rect_receipt(
                   &graphics_loader, &rect_receipt) && rect_receipt.valid &&
                   rect_receipt.table_hash != 0u &&
                   rect_receipt.floor_row_hash != 0u &&
                   rect_receipt.ceiling_row_hash != 0u,
               "the source Amiga QUERY_BLIT_RECT rows are available");
        expect(dm2_v1_gdat_scene_m11_command_plan_build(
                   &graphics_loader, 2u, &scene_plan) && scene_plan.valid &&
                   scene_plan.command_hash != 0u &&
                   scene_plan.commands[0].width == floor_metadata.width &&
                   scene_plan.commands[0].height == floor_metadata.height &&
                   scene_plan.commands[1].width == ceiling_metadata.width &&
                   scene_plan.commands[1].height == ceiling_metadata.height,
               "the real Amiga GRAPHICSSET 2 scene builds a complete plane plan");
        expect(scene_plan.commands[0].format == DM2_IMG_FMT_IMG3 &&
                   scene_plan.commands[1].format == DM2_IMG_FMT_IMG3 &&
                   scene_plan.commands[0].palette_hash != 0u &&
                   scene_plan.commands[1].palette_hash != 0u,
               "the Amiga floor and ceiling retain their decoded IMG3 local palettes");
        {
            int physical_palette_indices = 1;
            for (int color = 0; color < 16; ++color) {
                if (scene_plan.commands[0].palette16[color] != (uint8_t)color ||
                    scene_plan.commands[1].palette16[color] != (uint8_t)color) {
                    physical_palette_indices = 0;
                    break;
                }
            }
            expect(physical_palette_indices,
                   "Amiga C4-decoded scene indices bind directly to its physical 16-colour palette");
        }
        expect(dm2_v1_gdat_scene_m11_command_plan_draw_order_valid(
                   &scene_plan),
               "the Amiga source RECT_700/RECT_701 draw order binds to the scene plan");
        expect(dm2_v1_gdat_wall_m11_command_plan_build(
                   &graphics_loader, 2u, &wall_plan) && wall_plan.valid &&
                   wall_plan.command_count > 0u && wall_plan.command_hash != 0u,
               "the real Amiga GRAPHICSSET 2 wall images build an M11 plan");
    }
    dm2_v1_gdat_scene_m11_command_plan_free(&scene_plan);
    dm2_v1_gdat_wall_m11_command_plan_free(&wall_plan);
    dm2_v1_asset_loader_free(&graphics_loader);
    expect(profile.music_map_verified && profile.music_map_size == 176u,
           "boot admits the original Amiga CD.DAT map in RAM");
    expect(profile.amiga_mods_ready, "boot retains the complete Amiga P41A set");
    if (profile.amiga_mods_ready) {
        size_t size = profile.amiga_mod_sizes[0];
        uint8_t *copy = malloc(size);
        expect(copy != NULL, "allocate MOD corruption fixture");
        if (copy) {
            memcpy(copy, profile.amiga_mod_bytes[0], size);
            copy[size - 1u] ^= 1u;
            expect(!dm2_v1_boot_amiga_mod_matches(0, copy, size),
                   "reject altered MOD despite an intact P41A header");
            free(copy);
        }
    }
    /* FNV-1a receipts of the libxmp p40.c reference output. The reference
     * outputs were also checked against the published SHA-256 golden set.
     * Only digests are retained here, never original or depacked music. */
    static const uint64_t reference_fnv[10] = {
        UINT64_C(0xc4ca73da96ac1536), UINT64_C(0x9d9e4260ade86428),
        UINT64_C(0x04f380c8e4962d37), UINT64_C(0xf28d6f37300454b3),
        UINT64_C(0xa6549dc4947fced0), UINT64_C(0x827654fbc6eb0eed),
        UINT64_C(0x858fd553e838c421), UINT64_C(0x2e0529b9bbbf7f31),
        UINT64_C(0xa2e6ffe10c075b52), UINT64_C(0x820a69eaff2dde4d)
    };
    if (profile.amiga_mods_ready) {
        for (int track = 0; track < 10; ++track) {
            uint8_t *decoded = NULL;
            size_t decoded_size = 0;
            int ok = dm2_v1_p41a_depack(profile.amiga_mod_bytes[track],
                profile.amiga_mod_sizes[track], &decoded, &decoded_size);
            expect(ok && decoded_size >= 1084u &&
                   memcmp(decoded + 1080u, "M.K.", 4u) == 0,
                   "original P41A decodes to a ProTracker module");
            if (ok) {
                uint64_t hash = UINT64_C(14695981039346656037);
                for (size_t j = 0; j < decoded_size; ++j) {
                    hash ^= decoded[j];
                    hash *= UINT64_C(1099511628211);
                }
                expect(hash == reference_fnv[track],
                       "decoded track matches the libxmp reference receipt");
            }
            free(decoded);
            DM2_V1_AmigaMusicDecoder *music = dm2_v1_amiga_music_decoder_open(
                profile.amiga_mod_bytes[track], profile.amiga_mod_sizes[track]);
            expect(music != NULL, "libxmp admits the original depacked module");
            if (music) {
                int16_t pcm[4096];
                expect(dm2_v1_amiga_music_decoder_render(music, pcm, sizeof(pcm)),
                       "original module renders stereo PCM");
                dm2_v1_amiga_music_decoder_close(music);
            }
        }
    }
    for (int map = 0; map < 44; ++map) {
        int track = -1;
        size_t size = 0u;
        const uint8_t *mod = dm2_v1_boot_amiga_mod_for_level(&profile, map, &size);
        int mapped = dm2_v1_boot_music_track_for_level(&profile, map, 0, 0, &track);
        expect(mapped ? (track >= 0 && track < 10 &&
                          mod == profile.amiga_mod_bytes[track] && size >= 16u &&
                          memcmp(mod, "P41A", 4u) == 0)
                      : (mod == NULL && size == 0u),
               "Amiga CD.DAT resolves to an owned packed MOD or no track");
    }
    expect(profile.amiga_animation_media_verified &&
               profile.amiga_swsh_bytes && profile.amiga_swsh_byte_count == 28364u &&
               profile.amiga_titl_bytes && profile.amiga_titl_byte_count == 590134u &&
               profile.amiga_enda_bytes && profile.amiga_enda_byte_count == 650116u &&
               profile.amiga_swsh_stream.valid &&
               profile.amiga_titl_stream.valid && profile.amiga_enda_stream.valid,
           "boot retains the authenticated Amiga startup animations in RAM");
    expect(strstr(profile.graphics_path, "::DM2_archive.LZX/GRAPHICS.DAT") != NULL &&
               strstr(profile.dungeon_path, "::DM2_archive.LZX/DUNGEON.DAT") != NULL,
           "boot records nested media provenance instead of a cache path");
    expect(strcmp(profile.asset_root, root) == 0 &&
               strstr(profile.asset_root, "::") == NULL,
           "boot retains the selected outer archive as the runtime media owner");
    expect(dm2_v1_boot_enter_game(&profile) == 0,
           "the admitted original Amiga buffers complete DM2 boot");
    memset(&graphics_loader, 0, sizeof(graphics_loader));
    expect(dm2_v1_asset_loader_init(&graphics_loader, profile.graphics_mem,
                                    profile.graphics_mem_size) == 0,
           "the authenticated Amiga GRAPHICS.DAT remains available after boot");
    {
        DM2_V1_GdatImageMetadata squad_panel_metadata;
        DM2_V1_GdatImageMetadata squad_figure_metadata;
        DM2_V1_BootExpandedRectReceipt squad_panel_rect;
        DM2_V1_BootExpandedRectReceipt squad_formation_rect;
        int panel_width = 0;
        int panel_height = 0;
        DM2_ImageFormat panel_format = DM2_IMG_FMT_UNKNOWN;
        uint8_t panel_palette[16];
        uint8_t *panel_pixels;
        uint32_t panel_palette_hash = 0u;
        memset(&squad_panel_metadata, 0, sizeof(squad_panel_metadata));
        memset(&squad_figure_metadata, 0, sizeof(squad_figure_metadata));
        memset(&squad_panel_rect, 0, sizeof(squad_panel_rect));
        memset(&squad_formation_rect, 0, sizeof(squad_formation_rect));
        expect(dm2_v1_asset_loader_uses_physical_16_color_palette(
                   &graphics_loader),
               "the authenticated Amiga GDAT selects its physical 16-color palette");
        expect(dm2_v1_asset_load_image_metadata(
                   &graphics_loader, DM2_GDAT_CATEGORY_GRAPHICSSET, 2u,
                   0xf5u, &squad_panel_metadata) &&
                   squad_panel_metadata.width == 43u &&
                   squad_panel_metadata.height == 43u &&
                   squad_panel_metadata.bits_per_pixel == 4u,
               "the authentic Amiga four-member squad panel is a 43x43 C4 image");
        expect(dm2_v1_boot_query_expanded_rect_receipt(
                   &profile, 47u, &squad_panel_rect) &&
                   squad_panel_rect.valid && squad_panel_rect.receipt_hash &&
                   squad_panel_rect.rect.x == 253 &&
                   squad_panel_rect.rect.y == 62 &&
                   squad_panel_rect.rect.w == 43 &&
                   squad_panel_rect.rect.h == 43,
               "Amiga squad-panel placement comes from authenticated RECT_47");
        panel_pixels = dm2_v1_asset_load_image_field(
            &graphics_loader, DM2_GDAT_CATEGORY_GRAPHICSSET, 2u, 0xf5u,
            &panel_width, &panel_height, &panel_format);
        expect(panel_pixels && panel_width == 43 && panel_height == 43 &&
                   panel_format == DM2_IMG_FMT_IMG3,
               "the Amiga squad panel decodes from authentic IMG3 source data");
        expect(dm2_v1_asset_load_image_local_palette(
                   &graphics_loader, DM2_GDAT_CATEGORY_GRAPHICSSET, 2u,
                   0xf5u, panel_palette, &panel_palette_hash) &&
                   panel_palette_hash != 0u,
               "the Amiga squad image resolves a source palette receipt");
        for (int color = 0; color < 16; ++color) {
            expect(panel_palette[color] == (uint8_t)color,
                   "Amiga C4 colors index the physical palette without tail remapping");
        }
        dm2_v1_asset_free_pixels(panel_pixels);
        expect(dm2_v1_asset_load_image_metadata(
                   &graphics_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                   6u, 0u, &squad_figure_metadata) &&
                   squad_figure_metadata.width == 136u &&
                   squad_figure_metadata.height == 17u &&
                   squad_figure_metadata.bits_per_pixel == 4u,
               "the original Amiga party icon is its 136x17 eight-frame squad sheet");
        {
            DM2_V1_GdatHudM11CommandPlan figure_plan;
            DM2_V1_InterfaceRect figure_rect;
            DM2_V1_ViewportRect figure_destination;
            DM2_V1_GdatHudM11Command *figure;
            memset(&figure_plan, 0, sizeof(figure_plan));
            expect(dm2_v1_boot_query_expanded_rect_receipt(
                       &profile, 0x4fu, &squad_formation_rect) &&
                       squad_formation_rect.valid &&
                       squad_formation_rect.raw4_hash &&
                       dm2_v1_boot_query_blit_rect_for_dimensions(
                           &profile, 0x35u, 17, 17, &figure_rect) &&
                       figure_rect.w == 17 && figure_rect.h == 17,
                   "the Amiga squad figure uses the source formation and icon rectangles");
            figure_destination = (DM2_V1_ViewportRect){
                figure_rect.x, figure_rect.y,
                figure_rect.w, figure_rect.h };
            /* SKUL.FTL 0x13f80 draws every champion from sheet 0 and lets his
             * own color through where the sheet holds color 2. */
            for (int hero = 0; hero < 4; ++hero) {
                static const uint8_t colors[4] = { 7u, 11u, 8u, 14u };
                int own = 0, left = 0;
                memset(&figure_plan, 0, sizeof(figure_plan));
                figure_plan.valid = 1;
                expect(dm2_v1_gdat_hud_m11_command_plan_append_amiga_squad_figure(
                           &graphics_loader, &figure_plan, hero, 0, 0, 0,
                           &figure_destination, squad_formation_rect.raw4_hash) &&
                           figure_plan.command_count == 1 &&
                           figure_plan.commands[0].gdat_field == 0,
                       "every Amiga champion has a figure");
                if (figure_plan.command_count == 1)
                    for (int i = 0; i < 17 * 17; ++i) {
                        own += figure_plan.commands[0].pixels[i] == colors[hero];
                        left += figure_plan.commands[0].pixels[i] == 2u;
                    }
                expect(own > 20 && left == 0,
                       "every Amiga champion figure wears his own color");
                dm2_v1_gdat_hud_m11_command_plan_free(&figure_plan);
            }
            memset(&figure_plan, 0, sizeof(figure_plan));
            figure_plan.valid = 1;
            expect(dm2_v1_gdat_hud_m11_command_plan_append_amiga_squad_figure(
                       &graphics_loader, &figure_plan, 0, 0, 0, 0,
                       &figure_destination, squad_formation_rect.raw4_hash) &&
                       figure_plan.command_count == 1,
                   "the source-facing Amiga squad frame is cropped from authentic GDAT pixels");
            figure = &figure_plan.commands[0];
            expect(figure->kind ==
                       DM2_V1_GDAT_HUD_M11_COMMAND_AMIGA_SQUAD_FIGURE &&
                       figure->format == DM2_IMG_FMT_IMG3 &&
                       figure->width == 17 && figure->height == 17 &&
                       figure->source_transparency_key == 12u &&
                       figure->destination_rect_id == 0x35u &&
                       figure->destination_table_hash ==
                           squad_formation_rect.raw4_hash &&
                       figure->palette_hash && figure->decoded_hash,
                   "the cropped Amiga squad figure retains its source palette, transparency, and placement");
            dm2_v1_gdat_hud_m11_command_plan_free(&figure_plan);
        }
    }
    expect(dm2_v1_boot_interface_hud_layout(&profile, &hud_layout) &&
               hud_layout.valid && hud_layout.table_hash != 0u &&
               hud_layout.portrait_valid_mask == 0x0fu &&
               hud_layout.name_valid_mask == 0x0fu &&
               hud_layout.status_valid_mask[0] == 0x07u &&
               hud_layout.status_valid_mask[1] == 0x07u &&
               hud_layout.status_valid_mask[2] == 0x07u &&
               hud_layout.status_valid_mask[3] == 0x07u,
           "the authentic Amiga RAW4 table supplies all four HUD slot layouts");

    {
        DM2_V1_ViewportState viewport;
        DM2_V1_HudPartyState party;
        DM2_V1_InterfaceRect full = {0}, half = {0}, portrait = {0}, name = {0};
        uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT] = {0};
        uint8_t palette[16];
        static const uint8_t font[6 * 128] = { ['A'] = 0x10 };
        for (int i = 0; i < 16; ++i) palette[i] = (uint8_t)i;
        memset(&party, 0, sizeof(party));
        party.champion_count = 1;
        party.champions[0].occupied = 1;
        party.champions[0].portrait_type_source_bound = 1;
        strcpy(party.champions[0].name, "A");
        party.champions[0].state_source_bound = 1;
        party.champions[0].stat_bar_color_source_bound = 1;
        party.champions[0].stat_bar_color = 7;
        party.champions[0].stat_scale_source_bound = 1;
        party.champions[0].stat_scale[0] = 5000;
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        viewport.asset_profile = &profile;
        dm2_v1_viewport_set_hud_party(&viewport, &party);
        dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &hud_layout);
        dm2_v1_viewport_set_gdat_interface_palette(&viewport, 1, 1u, palette);
        dm2_v1_viewport_set_gdat_interface_font(&viewport, font, 1u);
        expect(dm2_v1_boot_hud_portrait_rect(&profile, 0, 0, &portrait) &&
                   portrait.w == 32 && portrait.h == 29,
               "Amiga portrait uses its original decoded dimensions");
        expect(dm2_v1_boot_query_blit_rect_for_dimensions(
                   &profile, 165u, 5, 5, &name),
               "Amiga champion name resolves through QUERY_BLIT_RECT");
        expect(dm2_v1_boot_query_blit_rect_for_dimensions(
                   &profile, 193u, hud_layout.status[0][0].w,
                   hud_layout.status[0][0].h, &full) &&
               dm2_v1_boot_query_blit_rect_for_dimensions(
                   &profile, 193u, hud_layout.status[0][0].w,
                   hud_layout.status[0][0].h / 2, &half),
               "Amiga status bars resolve through source QUERY_BLIT_RECT");
        dm2_v1_render_ui_chrome(&viewport);
        expect(name.x >= 0 && name.y >= 0 && name.x < DM2_VP_WIDTH &&
                   name.y < DM2_VP_HEIGHT &&
                   framebuffer[name.y * DM2_VP_WIDTH + name.x] == 9,
               "leader name uses the source font geometry and orange color");
        expect(full.w > 0 && full.h > 0 && half.w > 0 && half.h > 0 &&
               full.x >= 0 && full.y >= 0 && full.x + full.w <= DM2_VP_WIDTH &&
               full.y + full.h <= DM2_VP_HEIGHT &&
               half.x >= 0 && half.y >= 0 && half.x < DM2_VP_WIDTH &&
               half.y < DM2_VP_HEIGHT &&
               framebuffer[half.y * DM2_VP_WIDTH + half.x] == 7 &&
               framebuffer[full.y * DM2_VP_WIDTH + full.x] == 0,
               "half health fills the source-anchored end of the status bar");
        memset(framebuffer, 0, sizeof(framebuffer));
        viewport.blocked_material_mask = 0u;
        party.champions[0].current_hp_source_bound = 1;
        party.champions[0].current_hp = 0;
        party.champions[0].portrait_type_source_bound = 0;
        dm2_v1_viewport_set_hud_party(&viewport, &party);
        dm2_v1_render_ui_chrome(&viewport);
        expect(!(viewport.blocked_material_mask &
                   DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_PORTRAIT) &&
                   viewport.asset_hud_portrait_drawn_count == 0 &&
                   half.x >= 0 && half.y >= 0 && half.x < DM2_VP_WIDTH &&
                   half.y < DM2_VP_HEIGHT &&
                   framebuffer[half.y * DM2_VP_WIDTH + half.x] == 0,
               "dead champion draws the name without a portrait or stat fill");
    }

    memset(&interface_palette, 0, sizeof(interface_palette));
    expect(dm2_v1_boot_interface_palette(&profile, &interface_palette) &&
               interface_palette.hash != 0u,
           "the native Amiga interface palette binds without a PC palette-table fallback");
    memset(&rect7_receipt, 0, sizeof(rect7_receipt));
    expect(dm2_v1_boot_query_expanded_rect_receipt(&profile, 7u,
                                                   &rect7_receipt) &&
               rect7_receipt.valid && rect7_receipt.rect_id == 7u &&
               rect7_receipt.rect.x == 0 && rect7_receipt.rect.y == 40 &&
               rect7_receipt.rect.w == 224 && rect7_receipt.rect.h == 136 &&
               rect7_receipt.raw4_bytes && rect7_receipt.raw4_byte_count &&
               rect7_receipt.receipt_hash,
           "Amiga runtime clips its 224x136 room viewport through authenticated RECT_7");
    dm2_v1_boot_cleanup(&profile);
    if (failures != 0) {
        return 1;
    }
    puts("PASS: DM2 Amiga boot remains memory-owned from original installer media");
    return 0;
}
