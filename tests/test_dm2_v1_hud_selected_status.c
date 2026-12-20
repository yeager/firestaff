/* SKProject selected champion text is drawn only for a living champion. */
#include "dm2_v1_boot.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <string.h>

/* No font or stats receipt is supplied. The live selected hero must request
 * the missing text, while the dead selected hero must not request it. */
static int selected_status_block_count(int selected, int hp)
{
    static DM2_V1_BootProfile profile;
    static DM2_V1_ViewportState viewport;
    static uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_HudPartyState party;

    memset(&party, 0, sizeof(party));
    memset(&profile, 0, sizeof(profile));
    profile.platform = DM2_PLATFORM_PC_EN;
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

int main(void)
{
    int unselected = selected_status_block_count(0, 0);
    if (selected_status_block_count(1, 0) != unselected ||
        selected_status_block_count(1, 1) != unselected + 1) {
        fputs("FAIL: selected champion 3-stat text ownership\n", stderr);
        return 1;
    }
    puts("DM2 selected champion status: ok");
    return 0;
}
