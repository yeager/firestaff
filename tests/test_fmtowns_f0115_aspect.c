#include <stdio.h>
#include <string.h>
#include "csb_v1_fmtowns_f0115_aspect.h"
#include "../src/csb/csb_v1_viewport_pc34_compat.c"

/* The dungeon record supplies type/count. Active state supplies per-slot
 * directions and aspect bits, as in the actual viewport collector. */
int csb_v1_runtime_group_overlay_info(
    const CSB_V1_DungeonData *dungeon, uint16_t thing,
    CSB_V1_RuntimeGroupOverlayInfo *out)
{
    (void)dungeon; (void)thing;
    memset(out, 0, sizeof(*out));
    out->creature_type = 0;
    out->visible_count = 2;
    return 1;
}

int main(void)
{
    static CSB_V1_RuntimeProfile runtime;
    CSB_V1_RuntimeGroupOverlayInfo info;
    CSB_V1_ViewportRuntimeGroupOverlayPlacement placement;
    CSB_V1_ViewportRuntimeGroupSpriteBlit blit;
    CSB_V1_RuntimeActiveGroupState *active = &runtime.active_group_state[0];
    CSB_V1_FmtownsF0115AspectPlan plan;
    int slot;
    runtime.dungeon_handle = (CSB_V1_DungeonData *)&runtime;
    active->valid = 1;
    active->group_thing = 123;
    active->directions = 0;
    active->aspect[0] = 0;
    active->aspect[1] = 0xc0;
    if (!csb_v1_viewport_runtime_group_overlay_info(
            &runtime, 123, 0, 0, &info)) return 1;
    for (slot = 0; slot < 2; ++slot) {
        memset(&placement, 0, sizeof(placement));
        placement.visible = 1;
        placement.sprite_creature_type = 0;
        csb_v1_viewport_runtime_group_apply_slot(&info, slot, &placement);
        if (!csb_v1_viewport_runtime_group_sprite_blit(&placement, &blit))
            return 2;
        plan = csb_v1_fmtowns_f0115_aspect_plan(0x24, 2, blit.direction,
                                                blit.aspect_frame);
        if (plan.bitmap_offset != slot || plan.mirror != slot) {
            fprintf(stderr, "slot %d offset %d mirror %d\n",
                    slot, plan.bitmap_offset, plan.mirror);
            return 3;
        }
    }
    for (int party = 0; party < 4; ++party) {
        for (int delta = 1; delta <= 3; delta += 2) {
            plan = csb_v1_fmtowns_f0115_aspect_plan(
                0x08, party, (party - delta) & 3, 0);
            if (plan.bitmap_offset != 1 || plan.mirror != (delta == 1))
                return 7;
        }
    }
    plan = csb_v1_fmtowns_f0115_aspect_plan(0x3c, 1, 0, 0xc0);
    if (plan.bitmap_offset != 1 || !plan.mirror) return 4;
    plan = csb_v1_fmtowns_f0115_aspect_plan(0x3c, 0, 0, 0xc0);
    if (plan.bitmap_offset != 2 || plan.mirror) return 5;
    plan = csb_v1_fmtowns_f0115_aspect_plan(0x04, 2, 0, 0x40);
    if (plan.bitmap_offset != 0 || !plan.mirror) return 6;
    return 0;
}
