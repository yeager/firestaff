#include "dm1_v1_fmtowns_f0115_d0c_items.h"

#include <string.h>

/* ReDMCSB COORD.C G3024_s_LayoutData09 records 2536/2537, C696 zone
 * records 2500..2560: type 7 anchored rectangles, parent record 4. */
static const int k_d0c_anchor_x[2] = {66, 158};
static const int k_d0c_anchor_y = 131;
static const unsigned char k_f20_object_pile_shift_indices[16][2] = {
    {2,5},{0,6},{5,7},{3,0},{7,1},{1,2},{6,3},{3,3},
    {5,5},{2,6},{7,7},{1,0},{3,1},{6,2},{1,3},{5,3}
};
static const signed char k_f20_d0_shift_set[8] = {0,1,2,3,0,-3,-2,-1};
/* ReDMCSB DUNGEON.C G0237 ObjectInfo[].ObjectAspectIndex, entries 0..179.
 * Keep this separate from G0209: the aspect number is not a bitmap offset. */
static const unsigned char k_f20_object_aspect[180] = {
    1,0,67,67,67,67,67,67,2,2,2,2,2,2,2,2,
    2,2,68,68,68,68,80,38,38,35,37,11,12,12,39,17,
    12,12,12,12,12,12,12,42,12,13,13,21,21,33,43,44,
    14,45,16,46,11,47,48,49,50,11,31,31,11,11,11,51,
    32,30,65,45,82,23,23,23,55,8,24,24,24,24,69,24,
    24,69,7,7,57,23,23,29,69,69,24,24,53,53,9,9,
    9,54,54,10,54,19,19,19,19,9,19,52,20,22,56,10,
    52,20,22,56,10,52,20,22,56,10,52,19,22,81,84,34,
    6,15,15,40,41,4,83,4,18,18,18,18,18,18,18,18,
    62,62,62,62,62,62,62,62,76,3,60,61,27,28,25,26,
    71,70,5,66,15,15,58,59,59,79,63,64,72,73,74,75,
    77,78,74,41
};

/* ReDMCSB DUNVIEW.C G0209 FirstNativeBitmapRelativeIndex, entries 0..84. */
static const unsigned char k_f20_first_native_relative[85] = {
    0,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,
    17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,
    33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,
    49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,
    65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,
    81,82,83,84,85
};

/* ReDMCSB DUNVIEW.C G0209 GraphicInfo. Bit 0 flips on right-side cells. */
static const unsigned char k_f20_graphic_info[85] = {
    0x11,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
    0,0,0,0,0
};

enum {
    F20_FIRST_OBJECT_BITMAP = 360,
    F20_C2500_ZONE_D0C = 2500 + 9 * 4,
    F20_VIEWPORT_WIDTH = 224,
    F20_VIEWPORT_HEIGHT = 136,
    F20_C10_TRANSPARENT = 10
};

int dm1_v1_fmtowns_f0115_d0c_item_mapping(
    unsigned int object_info_index,
    unsigned int *aspect_index,
    unsigned int *graphic_index,
    unsigned int *graphic_info)
{
    unsigned int aspect;
    if (object_info_index >= 180u || !aspect_index || !graphic_index ||
        !graphic_info) return 0;
    aspect = k_f20_object_aspect[object_info_index];
    if (aspect >= 85u) return 0;
    *aspect_index = aspect;
    *graphic_index = F20_FIRST_OBJECT_BITMAP +
                     k_f20_first_native_relative[aspect];
    *graphic_info = k_f20_graphic_info[aspect];
    return 1;
}

int dm1_v1_fmtowns_f0115_d0c_item_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan)
{
    DM1_V1_FmtownsF0115D0cItemPlan plan;
    const int viewport_y = 0;
    unsigned int aspect_index, graphic_index, graphic_info;
    const int shift_x = object_shift_index < 16u
        ? k_f20_d0_shift_set[k_f20_object_pile_shift_indices[object_shift_index][0]]
        : 0;
    const int shift_y = object_shift_index < 16u
        ? k_f20_d0_shift_set[k_f20_object_pile_shift_indices[object_shift_index][1]]
        : 0;
    int left, top, right, bottom;
    if (!out_plan ||
        (relative_cell != 0 && relative_cell != 1) ||
        object_shift_index >= 16u || source_width <= 0 || source_height <= 0 ||
        !dm1_v1_fmtowns_f0115_d0c_item_mapping(
            object_info_index, &aspect_index, &graphic_index,
            &graphic_info)) return 0;
    memset(&plan, 0, sizeof(plan));
    plan.object_info_index = object_info_index;
    plan.aspect_index = aspect_index;
    plan.graphic_index = graphic_index;
    plan.zone_index = F20_C2500_ZONE_D0C + (unsigned int)relative_cell;
    plan.viewport_y = viewport_y;
    plan.transparent_color = F20_C10_TRANSPARENT;
    plan.scale_percent = 100;
    plan.palette_map_applied = 0;
    /* F0115:4941 flips the two right cells in the center lane only when the
     * exact G0209 GraphicInfo has MASK0x0001_FLIP_ON_RIGHT. */
    plan.flip_horizontal = (relative_cell == 1) && (graphic_info & 1u);

    /* F0635 COORD.C:2355-2357 applies record type 7's center/bottom
     * anchor. C2500's parent chain is record 4 -> record 3: viewport
     * origin (0,0), dimensions 224x136 (COORD.C:1656-1657). */
    left = k_d0c_anchor_x[relative_cell] + shift_x -
           ((source_width + 1) >> 1);
    top = k_d0c_anchor_y + shift_y - (source_height - 1);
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

int dm1_v1_fmtowns_f0115_d0c_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height)
{
    int changed = 0;
    if (!plan || !plan->valid || !source_pixels || !framebuffer ||
        plan->graphic_index < F20_FIRST_OBJECT_BITMAP ||
        plan->graphic_index >= F20_FIRST_OBJECT_BITMAP + 86u ||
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
            const int source_x = plan->flip_horizontal
                ? source_width - 1 - (plan->source_x + x)
                : plan->source_x + x;
            const uint8_t color = source_pixels[
                (size_t)(plan->source_y + y) * (size_t)source_width +
                (size_t)source_x];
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
