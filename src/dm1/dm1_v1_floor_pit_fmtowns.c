#include "dm1_v1_floor_pit_fmtowns.h"

#include <string.h>

/* ReDMCSB DEFS.H MEDIA020:2270-2284 assigns F20 pit graphics 49-62,
 * distinct from PC34 MEDIA720's 50-63. DUNVIEW.C F0116..F0127 selects the
 * corresponding F20 graphic and C850..C861 zone for each square. COORD.C
 * G3021 (records 850..861) anchors left/center/right at x=0/112/223 and
 * y=66/77/93/124 inside the 224x136 viewport. F0635 then clips the native
 * bitmap; it does not scale it. Right-lane F0105 mirrors the whole bitmap. */
static const DM1_V1_FmtownsFloorPitPlan s_plans[] = {
    {3, -1, 49, -1, 850, 0, 0, 0, 66},
    {3,  0, 50, -1, 851, 0, 1, 0, 66},
    {3,  1, 49, -1, 852, 1, 0, 1, 66},
    {2, -1, 51, 57, 853, 0, 0, 0, 77},
    {2,  0, 52, 58, 854, 0, 1, 0, 77},
    {2,  1, 51, 57, 855, 1, 0, 1, 77},
    {1, -1, 53, 59, 856, 0, 0, 0, 93},
    {1,  0, 54, 60, 857, 0, 1, 0, 93},
    {1,  1, 53, 59, 858, 1, 0, 1, 93},
    {0, -1, 55, 61, 859, 0, 0, 0, 124},
    {0,  0, 56, 62, 860, 0, 1, 0, 124},
    {0,  1, 55, 61, 861, 1, 0, 1, 124}
};

int dm1_v1_fmtowns_floor_pit_plan_count(void)
{
    return (int)(sizeof(s_plans) / sizeof(s_plans[0]));
}

int dm1_v1_fmtowns_floor_pit_plan_at(int index,
                                     DM1_V1_FmtownsFloorPitPlan *out_plan)
{
    if (!out_plan || index < 0 || index >= dm1_v1_fmtowns_floor_pit_plan_count())
        return 0;
    *out_plan = s_plans[index];
    return 1;
}

int dm1_v1_fmtowns_floor_pit_plan(int rel_forward, int rel_side,
                                  DM1_V1_FmtownsFloorPitPlan *out_plan)
{
    int i;
    if (!out_plan) return 0;
    for (i = 0; i < dm1_v1_fmtowns_floor_pit_plan_count(); ++i) {
        if (s_plans[i].rel_forward == rel_forward &&
            s_plans[i].rel_side == rel_side) {
            *out_plan = s_plans[i];
            return 1;
        }
    }
    memset(out_plan, 0, sizeof(*out_plan));
    return 0;
}

int dm1_v1_fmtowns_floor_pit_square_is_open(int square)
{
    return (square & DM1_V1_FMTOWNS_FLOOR_PIT_OPEN_MASK) != 0;
}

int dm1_v1_fmtowns_floor_pit_square_is_invisible(int square)
{
    return dm1_v1_fmtowns_floor_pit_square_is_open(square) &&
        (square & DM1_V1_FMTOWNS_FLOOR_PIT_INVISIBLE_MASK) != 0;
}

int dm1_v1_fmtowns_floor_pit_resolve_blit(
    const DM1_V1_FmtownsFloorPitPlan *plan,
    int bitmap_width, int bitmap_height,
    DM1_V1_FmtownsFloorPitBlit *out_blit)
{
    DM1_V1_FmtownsFloorPitBlit blit;
    int x;
    if (out_blit) memset(out_blit, 0, sizeof(*out_blit));
    if (!plan || !out_blit || bitmap_width <= 0 || bitmap_height <= 0 ||
        plan->zone_index < 850 || plan->zone_index > 861 ||
        plan->y < 0 || plan->y >= DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_HEIGHT)
        return 0;
    if (plan->center_x)
        x = ((DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_WIDTH + 1) >> 1) -
            ((bitmap_width + 1) >> 1);
    else if (plan->right_x)
        x = DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_WIDTH - bitmap_width;
    else
        x = 0;
    memset(&blit, 0, sizeof(blit));
    blit.destination_x = x < 0 ? 0 : x;
    blit.destination_y = plan->y;
    blit.source_x = x < 0 ? -x : 0;
    blit.source_y = 0;
    blit.width = bitmap_width - blit.source_x;
    if (blit.width > DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_WIDTH - blit.destination_x)
        blit.width = DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_WIDTH - blit.destination_x;
    blit.height = bitmap_height;
    if (blit.height > DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_HEIGHT - blit.destination_y)
        blit.height = DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_HEIGHT - blit.destination_y;
    if (blit.width <= 0 || blit.height <= 0) return 0;
    *out_blit = blit;
    return 1;
}
