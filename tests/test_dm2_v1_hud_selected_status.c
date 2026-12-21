/* SKProject selected champion text is drawn only for a living champion. */
#include "dm2_v1_boot.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <string.h>

/* No font or stats receipt is supplied. The live selected hero must request
 * the missing text, while the dead selected hero must not request it. */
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
        framebuffer[14 * DM2_VP_WIDTH + 10] != 0x7eu) return 0;
    viewport.hud_party.champions[0].towns_current_hp = 1;
    return dm2_v1_render_fmtowns_status_bars(&viewport) &&
        framebuffer[14 * DM2_VP_WIDTH + 10] == 7u &&
        framebuffer[16 * DM2_VP_WIDTH + 15] == 0u &&
        framebuffer[14 * DM2_VP_WIDTH + 19] == 0x7eu;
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

int main(void)
{
    const DM2_Platform platforms[] = {
        DM2_PLATFORM_PC_EN, DM2_PLATFORM_PC_FR, DM2_PLATFORM_PC_JEWEL
    };
    for (size_t i = 0; i < sizeof(platforms) / sizeof(platforms[0]); ++i) {
        int unselected = selected_status_block_count(platforms[i], 0, 0);
        if (selected_status_block_count(platforms[i], 1, 0) != unselected ||
            selected_status_block_count(platforms[i], 1, 1) != unselected + 1) {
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
    puts("DM2 selected champion status: ok");
    return 0;
}
