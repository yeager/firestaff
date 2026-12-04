#include "dm1_v1_fmtowns_f0115_d0c_apple.h"

#include <string.h>

/* ReDMCSB COORD.C G3024_s_LayoutData09 records 2536/2537, C696 zone
 * records 2500..2560: type 7 anchored rectangles, parent record 4. */
static const int k_d0c_apple_anchor_x[2] = {66, 158};
static const int k_d0c_apple_anchor_y = 131;
static const unsigned char k_f20_object_pile_shift_indices[16][2] = {
    {2,5},{0,6},{5,7},{3,0},{7,1},{1,2},{6,3},{3,3},
    {5,5},{2,6},{7,7},{1,0},{3,1},{6,2},{1,3},{5,3}
};
static const signed char k_f20_d0_shift_set[8] = {0,1,2,3,0,-3,-2,-1};
enum {
    F20_OBJECT_INFO_APPLE = 156,
    F20_APPLE_ASPECT = 27,
    F20_APPLE_NATIVE_RELATIVE = 28,
    F20_FIRST_OBJECT_BITMAP = 360,
    F20_APPLE_NATIVE_BITMAP = F20_FIRST_OBJECT_BITMAP + F20_APPLE_NATIVE_RELATIVE,
    F20_C2500_ZONE_D0C = 2500 + 9 * 4,
    F20_VIEWPORT_WIDTH = 224,
    F20_VIEWPORT_HEIGHT = 136,
    F20_C10_TRANSPARENT = 10
};

int dm1_v1_fmtowns_f0115_d0c_apple_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cApplePlan *out_plan)
{
    DM1_V1_FmtownsF0115D0cApplePlan plan;
    const int viewport_y = 0;
    const int shift_x = object_shift_index < 16u
        ? k_f20_d0_shift_set[k_f20_object_pile_shift_indices[object_shift_index][0]]
        : 0;
    const int shift_y = object_shift_index < 16u
        ? k_f20_d0_shift_set[k_f20_object_pile_shift_indices[object_shift_index][1]]
        : 0;
    int left, top, right, bottom;
    if (!out_plan || object_info_index != F20_OBJECT_INFO_APPLE ||
        (relative_cell != 0 && relative_cell != 1) ||
        object_shift_index >= 16u || source_width <= 0 || source_height <= 0) return 0;
    memset(&plan, 0, sizeof(plan));
    plan.object_info_index = F20_OBJECT_INFO_APPLE;
    plan.aspect_index = F20_APPLE_ASPECT;
    plan.graphic_index = F20_APPLE_NATIVE_BITMAP;
    plan.zone_index = F20_C2500_ZONE_D0C + (unsigned int)relative_cell;
    plan.viewport_y = viewport_y;
    plan.transparent_color = F20_C10_TRANSPARENT;
    plan.scale_percent = 100;
    plan.palette_map_applied = 0;

    /* F0635 COORD.C:2355-2357 applies record type 7's center/bottom
     * anchor. C2500's parent chain is record 4 -> record 3: viewport
     * origin (0,0), dimensions 224x136 (COORD.C:1656-1657). */
    left = k_d0c_apple_anchor_x[relative_cell] + shift_x -
           ((source_width + 1) >> 1);
    top = k_d0c_apple_anchor_y + shift_y - (source_height - 1);
    right = left + source_width - 1;
    bottom = top + source_height - 1;

    /* F0635 clips the object rectangle to the 224x136 gameplay parent. */
    if (left < 0) {
        plan.source_x = -left;
        left = 0;
    }
    if (top < 0) {
        plan.source_y = -top;
        top = 0;
    }
    if (right >= F20_VIEWPORT_WIDTH) right = F20_VIEWPORT_WIDTH - 1;
    if (bottom >= viewport_y + F20_VIEWPORT_HEIGHT) {
        bottom = viewport_y + F20_VIEWPORT_HEIGHT - 1;
    }
    if (left > right || top > bottom) return 0;
    plan.destination_x = left;
    plan.destination_y = top;
    plan.destination_width = right - left + 1;
    plan.destination_height = bottom - top + 1;
    plan.valid = 1;
    *out_plan = plan;
    return 1;
}

int dm1_v1_fmtowns_f0115_d0c_apple_blit(
    const DM1_V1_FmtownsF0115D0cApplePlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height)
{
    int changed = 0;
    if (!plan || !plan->valid || !source_pixels || !framebuffer ||
        plan->graphic_index != F20_APPLE_NATIVE_BITMAP ||
        plan->transparent_color != F20_C10_TRANSPARENT ||
        plan->scale_percent != 100 || plan->palette_map_applied ||
        source_width <= 0 || source_height <= 0 || framebuffer_width <= 0 ||
        framebuffer_height <= 0 || plan->source_x < 0 || plan->source_y < 0 ||
        plan->destination_x < 0 || plan->destination_y < 0 ||
        plan->destination_x + plan->destination_width > framebuffer_width ||
        plan->destination_y + plan->destination_height > framebuffer_height ||
        plan->source_x + plan->destination_width > source_width ||
        plan->source_y + plan->destination_height > source_height) return 0;
    for (int y = 0; y < plan->destination_height; ++y) {
        for (int x = 0; x < plan->destination_width; ++x) {
            const uint8_t color = source_pixels[
                (size_t)(plan->source_y + y) * (size_t)source_width +
                (size_t)(plan->source_x + x)];
            if (color == F20_C10_TRANSPARENT) continue;
            if (color >= 16u) return 0;
            framebuffer[(size_t)(plan->destination_y + y) *
                        (size_t)framebuffer_width +
                        (size_t)(plan->destination_x + x)] = color;
            changed = 1;
        }
    }
    return changed;
}
