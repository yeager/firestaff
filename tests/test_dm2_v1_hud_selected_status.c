/* SKProject selected champion text is drawn only for a living champion. */
#include "dm2_v1_boot.h"
#include "dm2_v1_dos_command_slot_refresh.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_weather_gdat.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* No font or stats receipt is supplied. On the DOS sheet M11 draws this text
 * on the 224x136 page, so the viewport must not ask for it a second time. */
static int selected_status_block_count(DM2_Platform platform, int selected, int hp)
{
    static DM2_V1_BootProfile profile;
    static DM2_V1_ViewportState viewport;
    static uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_HudPartyState party;

    memset(&party, 0, sizeof(party));
    memset(&profile, 0, sizeof(profile));
    profile.platform = platform;
    party.champion_count = 1;
    party.status_hero_source_bound = 1;
    party.status_hero_index = selected ? 0 : -1;
    party.champions[0].occupied = 1;
    party.champions[0].current_hp_source_bound = 1;
    party.champions[0].current_hp = (int16_t)hp;
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.asset_profile = &profile;
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_render_ui_chrome(&viewport);
    return viewport.blocked_material_draw_count;
}

static int test_towns_status_strips(void)
{
    static DM2_V1_ViewportState viewport;
    static uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_InterfaceHudLayout layout;
    DM2_V1_HudPartyState party;

    memset(&layout, 0, sizeof(layout));
    memset(&party, 0, sizeof(party));
    layout.valid = 1;
    layout.status_valid_mask[0] = 7u;
    for (int stat = 0; stat < 3; ++stat) {
        layout.status[0][stat] = (DM2_V1_InterfaceRect){
            20, (int16_t)(20 + stat * 8), 20, 4
        };
    }
    party.champion_count = 1;
    party.champions[0].occupied = 1;
    party.champions[0].state_source_bound = 1;
    party.champions[0].stat_bar_color_source_bound = 1;
    party.champions[0].stat_bar_color = 7;
    party.champions[0].towns_current_hp_source_bound = 1;
    party.champions[0].stamina_pct = 50;
    party.champions[0].mana_pct = 100;
    memset(framebuffer, 0x7e, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &layout);
    viewport.gdat_interface_palette_ready = 1;
    viewport.gdat_interface_palette_hash = 1u;
    for (int i = 0; i < 16; ++i) viewport.gdat_interface_palette16[i] = (uint8_t)i;
    if (!dm2_v1_render_fmtowns_status_bars(&viewport) ||
        framebuffer[28 * DM2_VP_WIDTH + 20] != 0x7eu) return 0;
    viewport.hud_party.champions[0].towns_current_hp = 1;
    /* The layout rectangles are screen coordinates and are no longer halved
     * (commit bf9f5438dc): the stamina bar (20,28,20,4) at 50% covers x 20-29,
     * y 28-31, with its black shadow one pixel down and right. */
    return dm2_v1_render_fmtowns_status_bars(&viewport) &&
        framebuffer[28 * DM2_VP_WIDTH + 20] == 7u &&
        framebuffer[32 * DM2_VP_WIDTH + 30] == 0u &&
        framebuffer[28 * DM2_VP_WIDTH + 38] == 0x7eu;
}

static int test_towns_live_event_hero(void)
{
    static DM2_V1_ViewportState viewport;
    static uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_HudPartyState party;
    memset(&party, 0, sizeof(party));
    party.champion_count = 2;
    party.leader_index = 0; /* Last drawn party snapshot. */
    party.champions[0].leader = 1;
    if (!dm2_v1_hud_party_bind_towns_event_hero(&party, 1)) return 0;
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    if (viewport.hud_party.leader_index != 1 ||
        viewport.hud_party.champions[0].leader ||
        !viewport.hud_party.champions[1].leader) return 0;
    if (dm2_v1_hud_party_bind_towns_event_hero(&party, 2) ||
        party.leader_index != 1) return 0;
    return dm2_v1_hud_party_bind_towns_event_hero(&party, 0) &&
        party.leader_index == 0 && party.champions[0].leader &&
        !party.champions[1].leader;
}

static int test_source_gray_overlay(void)
{
    static DM2_V1_ViewportState viewport;
    static uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_ViewportRect rect = { 12, 9, 7, 5 };
    DM2_V1_InterfaceRect group = { 5, 7, 9, 9 };
    memset(framebuffer, 0x7e, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    if (dm2_v1_viewport_apply_gray_overlay_pixels(&viewport, &rect, &group))
        return 0;
    viewport.gdat_interface_palette_ready = 1;
    viewport.gdat_interface_palette16[0] = 0x21;
    if (!dm2_v1_viewport_apply_gray_overlay_pixels(&viewport, &rect, &group))
        return 0;
    /* Group-relative starting phase is 1 for this rectangle. */
    for (int y = 0; y < DM2_VP_HEIGHT; ++y)
        for (int x = 0; x < DM2_VP_WIDTH; ++x) {
            int in_rect = x >= 12 && x < 19 && y >= 9 && y < 14;
            uint8_t expected = in_rect && ((1 + x - 12 + y - 9) & 1) == 0
                ? 0x21 : 0x7e;
            if (framebuffer[y * DM2_VP_WIDTH + x] != expected) return 0;
        }
    memset(framebuffer, 0x7e, sizeof(framebuffer));
    rect = (DM2_V1_ViewportRect){ -2, 8, 5, 3 };
    if (!dm2_v1_viewport_apply_gray_overlay_pixels(&viewport, &rect, &group))
        return 0;
    for (int y = 8; y < 11; ++y)
        for (int x = 0; x < 3; ++x)
            if (framebuffer[y * DM2_VP_WIDTH + x] !=
                (((1 + (x + 2) + (y - 8)) & 1) == 0 ? 0x21 : 0x7e))
                return 0;
    group.w = 0;
    if (dm2_v1_viewport_apply_gray_overlay_pixels(&viewport, &rect, &group))
        return 0;
    /* Towns RECT_47 has a doubled anchor but a native 43x43 bitmap.
     * The resolved group and panel below use viewport coordinates. */
    group = (DM2_V1_InterfaceRect){ 228, 40, 92, 87 };
    rect = (DM2_V1_ViewportRect){ 253, 62, 43, 43 };
    memset(framebuffer, 0x7e, sizeof(framebuffer));
    if (!dm2_v1_viewport_apply_gray_overlay_pixels(&viewport, &rect, &group))
        return 0;
    for (int y = 0; y < DM2_VP_HEIGHT; ++y)
        for (int x = 0; x < DM2_VP_WIDTH; ++x) {
            int in_rect = x >= 253 && x < 296 && y >= 62 && y < 105;
            uint8_t expected = in_rect && ((1 + x - 253 + y - 62) & 1) == 0
                ? 0x21 : 0x7e;
            if (framebuffer[y * DM2_VP_WIDTH + x] != expected) return 0;
        }
    return 1;
}


/* Optional original-media proof of the DOS command-slot picture pass.
 * SKW_DRAW_PLAYER_NAME_AT_CMDSLOT paints 4/20 and 4/14 before the name. */
static int test_dos_command_slot_original(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    static DM2_V1_BootProfile boot;
    static DM2_V1_ViewportState viewport;
    static DM2_V1_GdatHudM11CommandPlan plan;
    static DM2_V1_GdatSceneM11CommandPlan scene;
    static uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_HudPartyState party = {0};
    DM2_V1_InterfaceHudLayout layout = {0};
    DM2_V1_InterfacePalette palette = {0};
    const uint8_t *font = NULL;
    uint32_t font_hash = 0;
    int ok = 0, text_pixels = 0;
    if (!archive || !archive[0]) return 1;
    dm2_v1_boot_profile_init(&boot);
    if (dm2_v1_boot_scan_assets(&boot, archive) ||
        dm2_v1_boot_enter_game(&boot) ||
        (boot.platform != DM2_PLATFORM_PC_EN &&
         boot.platform != DM2_PLATFORM_PC_FR &&
         boot.platform != DM2_PLATFORM_PC_JEWEL) ||
        !dm2_v1_boot_interface_hud_layout(&boot, &layout) ||
        !dm2_v1_boot_interface_palette(&boot, &palette) ||
        !dm2_v1_boot_interface_font_table(&boot, &font, &font_hash) ||
        !dm2_v1_boot_gdat_scene_m11_command_plan(&boot, 0, &scene))
        goto done;
    party.champion_count = 1;
    party.leader_index = 0;
    party.status_hero_source_bound = 1;
    party.status_hero_index = -1;
    party.dos_squad_route_valid = 1;
    party.dos_invisibility_source_bound = 1;
    party.dos_drag_position_source_bound = 1;
    party.dos_spell_selection_source_bound = 1;
    party.dos_sleeping_source_bound = 1;
    party.dos_spell_selected_hero_index = -1;
    party.towns_game_tick_source_bound = 1;
    party.champions[0].occupied = 1;
    party.champions[0].leader = 1;
    party.champions[0].current_hp_source_bound = 1;
    party.champions[0].current_hp = 100;
    party.champions[0].state_source_bound = 1;
    party.champions[0].stat_scale_source_bound = 1;
    party.champions[0].stat_bar_color_source_bound = 1;
    party.champions[0].dos_party_position_source_bound = 1;
    party.champions[0].dos_absdir_source_bound = 1;
    party.champions[0].dos_spell_cooldown_source_bound = 1;
    party.champions[0].towns_ench_aura_source_bound = 1;
    party.champions[0].damage_source_bound = 1;
    party.champions[0].damage_timeridx = -1;
    strcpy(party.champions[0].name, "TORHAM");
    party.dos_command_slot_name_source_bound = 1;
    party.dos_command_slot_hero_index = 0;
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(&boot, &party, &plan))
        goto done;
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.asset_profile = &boot;
    dm2_v1_viewport_set_asset_loader(&viewport, dm2_v1_boot_asset_loader(&boot));
    dm2_v1_viewport_set_hud_party(&viewport, &party);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_hud_material_plan(&viewport, &plan);
    dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, scene.graphicsset,
        scene.command_hash, scene.scene_colorkey, scene.scene_flags,
        scene.ambient_light, scene.highest_light_level, 0u, 0u, 0u, 0u,
        0u, scene.ambient_darkness);
    dm2_v1_viewport_set_gdat_scene_material_plan(&viewport, &scene);
    dm2_v1_viewport_set_gdat_interface_hud_layout(&viewport, &layout);
    dm2_v1_viewport_set_gdat_interface_palette(
        &viewport, 1, palette.hash, palette.palette16);
    dm2_v1_viewport_set_gdat_interface_font(&viewport, font, font_hash);
    dm2_v1_render_ui_chrome(&viewport);
    if (viewport.blocked_material_mask) goto done;
    for (int field = 14; field <= 20; field += 6) {
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(&boot);
        uint8_t local[16], *pixels;
        uint32_t hash = 0;
        int w = 0, h = 0, x0 = field == 14 ? 303 : 228;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        if (!dm2_v1_asset_load_image_local_palette(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field, local, &hash) ||
            !hash) goto done;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field, &w, &h, &format);
        if (!pixels) goto done;
        if (format != DM2_IMG_FMT_IMG3 || w != (field == 14 ? 17 : 74) || h != 9) {
            dm2_v1_asset_free_pixels(pixels);
            goto done;
        }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            int dx = x0 + x, dy = 40 + y;
            uint8_t index = pixels[y * w + x];
            uint8_t expected = index < 16 ? local[index] : index;
            uint8_t actual = framebuffer[dy * DM2_VP_WIDTH + dx];
            /* RECT_3D starts at (231,42), with a 35x5 text extent and
             * one-pixel strong-text shadow. */
            if (field == 20 && dx >= 231 && dx < 267 && dy >= 42 && dy < 48) {
                text_pixels += actual != expected;
            } else if (actual != expected) {
                dm2_v1_asset_free_pixels(pixels);
                goto done;
            }
        }
        dm2_v1_asset_free_pixels(pixels);
    }
    ok = text_pixels > 0;
done:
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    dm2_v1_boot_cleanup(&boot);
    return ok;
}


static int test_dos_command_slot_refresh(void)
{
    DM2_V1_DosCommandSlotRefresh s;
    int16_t delay = 0, mask = 0x0400;
    dm2_v1_dos_command_slot_refresh_reset(&s);
    s.dirty = 0;
    dm2_v1_dos_command_slot_screen_return(&s, &delay, 0);
    if (delay != 1 || s.dirty) return 0;
    delay = 0;
    dm2_v1_dos_command_slot_screen_return(&s, &delay, -1);
    if (delay || !s.dirty) return 0;
    /* Dirty forces a name even with a special panel, then clears bit 10. */
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, 1, 0, 0, 0);
    if (s.name_hero != 1 || s.name_event_hero != 0 || mask != 0 || s.dirty)
        return 0;
    /* No source name pass: retain the painted name and its color. */
    mask = (int16_t)0x8200;
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, 2, 2, 0, 1);
    if (s.name_hero != 1 || s.name_event_hero != 0 || mask != (int16_t)0x8200)
        return 0;
    /* A pending dirty refresh waits through the source countdown. */
    delay = 3;
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, 2, 2, 1, 1);
    if (delay != 2 || !s.dirty || s.name_hero != 1) return 0;
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, 2, 2, 0, 0);
    if (delay != 1 || !s.dirty || s.name_hero != 1) return 0;
    mask = (int16_t)0x8400;
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, 2, 2, 0, 0);
    if (delay || s.dirty || s.name_hero != 2 || s.name_event_hero != 2 ||
        mask != (int16_t)0x8000) return 0;
    /* Normal panels can repaint on a changed source cache. */
    mask = 0;
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, 0, 0, 0, 1);
    if (s.name_hero != 0 || s.name_event_hero != 0) return 0;
    dm2_v1_dos_command_slot_refresh_step(&s, &delay, &mask, -1, 0, 0, 0);
    return s.name_hero == -1;
}

int main(void)
{
    if (!test_dos_command_slot_refresh()) {
        fputs("FAIL: DOS command-slot refresh transaction\n", stderr);
        return 1;
    }
    const DM2_Platform platforms[] = {
        DM2_PLATFORM_PC_EN, DM2_PLATFORM_PC_FR, DM2_PLATFORM_PC_JEWEL
    };
    for (size_t i = 0; i < sizeof(platforms) / sizeof(platforms[0]); ++i) {
        int unselected = selected_status_block_count(platforms[i], 0, 0);
        if (selected_status_block_count(platforms[i], 1, 0) != unselected ||
            selected_status_block_count(platforms[i], 1, 1) != unselected) {
            fputs("FAIL: selected champion 3-stat text ownership\n", stderr);
            return 1;
        }
    }
    if (!test_towns_status_strips() || !test_towns_live_event_hero()) {
        fputs("FAIL: selected champion 3-stat text ownership\n", stderr);
        return 1;
    }
    if (!test_source_gray_overlay()) {
        fputs("FAIL: source gray overlay pixels\n", stderr);
        return 1;
    }
    if (!test_dos_command_slot_original()) {
        fputs("FAIL: DOS command-slot original pixels\n", stderr);
        return 1;
    }
    puts("DM2 selected champion status: ok");
    return 0;
}
