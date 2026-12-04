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
/* ReDMCSB DUNVIEW.C G0223 shift set 2: D2 back / D3 front. */
static const signed char k_f20_d3_shift_set[8] = {0,1,1,1,0,-1,-1,-1};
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
    F20_FIRST_DERIVED_OBJECT_BITMAP = 104,
    F20_C2500_ZONE_D0C = 2500 + 9 * 4,
    F20_C2500_ZONE_D3C = 2500,
    F20_VIEWPORT_WIDTH = 224,
    F20_VIEWPORT_HEIGHT = 136,
    F20_C10_TRANSPARENT = 10
};

/* MEDIA489_F20E_F20J divides G0213's ten-based values by ten before
 * F0721 writes them back as four-bit pixel indices (BLTSHRNK.C:1111-1121). */
static const unsigned char k_f20_g0213_d3_palette[16] = {
    0,12,1,3,4,3,0,6,3,9,10,11,0,2,14,13
};
static const unsigned char k_f20_g0214_d2_palette[16] = {
    0,1,2,3,4,3,6,7,5,9,10,11,12,13,14,15
};
static const signed char k_f20_d2_shift_set[8] = {
    0,1,1,2,0,-2,-1,-1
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

int dm1_v1_fmtowns_f0115_center_item_plan(
    unsigned int object_info_index,
    int relative_forward,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan)
{
    DM1_V1_FmtownsF0115D0cItemPlan plan;
    static const unsigned char first_derived_relative[85] = {
        [27] = 56, [63] = 130, [79] = 164
    };
    static const unsigned char f20_byte_width[85] = {
        [27] = 16, [63] = 8, [79] = 16
    };
    static const unsigned char f20_height[85] = {
        [27] = 15, [63] = 5, [79] = 9
    };
    const unsigned int scale = relative_forward == 2 ? 20u : 16u;
    const int view_square_index = relative_forward == 2 ? 3 : 0;
    const int anchor_x = relative_forward == 3
        ? (relative_cell == 2 ? 125 : 95)
        : (relative_cell == 2 ? 136 : 88);
    const int anchor_y = relative_forward == 3 ? 72 : 86;
    const signed char *shift_set = relative_forward == 2
        ? k_f20_d2_shift_set : k_f20_d3_shift_set;
    int shift_x, shift_y;
    int scaled_width, scaled_height, left, top, right, bottom;
    unsigned int aspect_index, graphic_index, graphic_info;

    if (!out_plan || (relative_forward != 2 && relative_forward != 3) ||
        (relative_cell != 2 && relative_cell != 3) ||
        object_shift_index >= 16u || source_width <= 0 || source_height <= 0 ||
        !dm1_v1_fmtowns_f0115_d0c_item_mapping(object_info_index,
            &aspect_index, &graphic_index, &graphic_info) ||
        (aspect_index != 27u && aspect_index != 63u && aspect_index != 79u) ||
        first_derived_relative[aspect_index] == 0u) {
        return 0;
    }
    shift_x = shift_set[
        k_f20_object_pile_shift_indices[object_shift_index][0]];
    shift_y = shift_set[
        k_f20_object_pile_shift_indices[object_shift_index][1]];

    /* F20 DUNVIEW.C passes G0209 ByteWidth through M078 then doubles it for
     * F0129's pixel-width argument. D2C uses scale 20; D3C uses scale 16.
     * Native GRAPHICS.DAT dimensions are only the F0129 sampling extent. */
    scaled_width = (((int)f20_byte_width[aspect_index] * (int)scale +
                     (int)(scale >> 1)) >> 5) * 2;
    scaled_height = ((int)f20_height[aspect_index] * (int)scale +
                     (int)(scale >> 1)) >> 5;
    if (scaled_width <= 0 || scaled_height <= 0) return 0;

    memset(&plan, 0, sizeof(plan));
    plan.object_info_index = object_info_index;
    plan.relative_forward = relative_forward;
    plan.relative_cell = relative_cell;
    plan.view_square_index = view_square_index;
    plan.aspect_index = aspect_index;
    plan.graphic_index = graphic_index;
    plan.derived_bitmap_index = F20_FIRST_DERIVED_OBJECT_BITMAP +
        first_derived_relative[aspect_index] + (scale == 20u ? 1u : 0u);
    plan.zone_index = F20_C2500_ZONE_D3C +
        (unsigned int)(view_square_index * 4 + relative_cell);
    plan.transparent_color = F20_C10_TRANSPARENT;
    plan.scale_percent = (int)((scale * 100u) / 32u);
    plan.scale_ratio = (int)scale;
    plan.scaled_width = scaled_width;
    plan.scaled_height = scaled_height;
    plan.palette_map_applied = 1;
    plan.flip_horizontal = relative_cell == 3 && (graphic_info & 1u) != 0u;
    /* F0675's F20 flipped variant uses the selected scale's cache slot +2. */
    plan.flip_derived_bitmap_index = plan.flip_horizontal
        ? plan.derived_bitmap_index + 2u : 0u;

    /* COORD.C G3024 type-7 records 2502/2503 and 2514/2515, clipped through
     * parent record 4 (224x136). */
    left = anchor_x + shift_x - ((scaled_width + 1) >> 1);
    top = anchor_y + shift_y - (scaled_height - 1);
    right = left + scaled_width - 1;
    bottom = top + scaled_height - 1;
    if (left < 0) { plan.source_x = -left; left = 0; }
    if (top < 0) { plan.source_y = -top; top = 0; }
    if (right >= F20_VIEWPORT_WIDTH) right = F20_VIEWPORT_WIDTH - 1;
    if (bottom >= F20_VIEWPORT_HEIGHT) bottom = F20_VIEWPORT_HEIGHT - 1;
    if (left > right || top > bottom) return 0;
    plan.destination_x = left;
    plan.destination_y = top;
    plan.destination_width = right - left + 1;
    plan.destination_height = bottom - top + 1;
    plan.valid = 1;
    *out_plan = plan;
    return 1;
}

int dm1_v1_fmtowns_f0115_d3c_item_plan(
    unsigned int object_info_index, int relative_cell,
    unsigned int object_shift_index, int source_width, int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan)
{
    return dm1_v1_fmtowns_f0115_center_item_plan(object_info_index, 3,
        relative_cell, object_shift_index, source_width, source_height,
        out_plan);
}

int dm1_v1_fmtowns_f0115_center_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height)
{
    int changed = 0;
    unsigned int expected_aspect, expected_graphic, graphic_info;
    const unsigned int expected_scale =
        plan && plan->relative_forward == 2 ? 20u : 16u;
    static const unsigned char f20_byte_width[85] = {
        [27] = 16, [63] = 8, [79] = 16
    };
    static const unsigned char f20_height[85] = {
        [27] = 15, [63] = 5, [79] = 9
    };
    if (!plan || !plan->valid || !source_pixels || !framebuffer ||
        (plan->object_info_index != 156u && plan->object_info_index != 170u &&
         plan->object_info_index != 169u) ||
        (plan->aspect_index != 27u && plan->aspect_index != 63u &&
         plan->aspect_index != 79u) ||
        plan->graphic_index != (plan->aspect_index == 27u ? 388u :
                                plan->aspect_index == 63u ? 424u : 440u) ||
        (plan->relative_forward != 2 && plan->relative_forward != 3) ||
        (plan->relative_cell != 2 && plan->relative_cell != 3) ||
        plan->view_square_index != (plan->relative_forward == 2 ? 3 : 0) ||
        plan->zone_index != 2500u +
            (unsigned int)(plan->view_square_index * 4 + plan->relative_cell) ||
        plan->scale_ratio != (int)expected_scale ||
        plan->derived_bitmap_index != F20_FIRST_DERIVED_OBJECT_BITMAP +
            (plan->aspect_index == 27u ? 56u :
             plan->aspect_index == 63u ? 130u : 164u) +
            (expected_scale == 20u ? 1u : 0u) ||
        !dm1_v1_fmtowns_f0115_d0c_item_mapping(plan->object_info_index,
            &expected_aspect, &expected_graphic, &graphic_info) ||
        plan->aspect_index != expected_aspect ||
        plan->graphic_index != expected_graphic ||
        plan->flip_horizontal !=
            (plan->relative_cell == 3 && (graphic_info & 1u) != 0u) ||
        plan->flip_derived_bitmap_index != (plan->flip_horizontal
            ? plan->derived_bitmap_index + 2u : 0u) ||
        plan->scaled_width !=
            (((int)f20_byte_width[plan->aspect_index] * (int)expected_scale +
              (int)(expected_scale >> 1)) >> 5) * 2 ||
        plan->scaled_height !=
            ((int)f20_height[plan->aspect_index] * (int)expected_scale +
             (int)(expected_scale >> 1)) >> 5 ||
        plan->transparent_color != 10 ||
        !plan->palette_map_applied || source_width <= 0 || source_height <= 0 ||
        framebuffer_width <= 0 || framebuffer_height <= 0 ||
        plan->source_x < 0 || plan->source_y < 0 ||
        plan->destination_x < 0 || plan->destination_y < 0 ||
        plan->destination_width <= 0 || plan->destination_height <= 0 ||
        plan->destination_x + plan->destination_width > framebuffer_width ||
        plan->destination_y + plan->destination_height > framebuffer_height) {
        return 0;
    }
    /* Destination dimensions may be clipped by C696; recover the full F0129
     * output extent from the source scale (M078) before applying the crop. */
    {
        const int full_width = plan->scaled_width;
        const int full_height = plan->scaled_height;
        if (full_width <= 0 || full_height <= 0 ||
            plan->source_x + plan->destination_width > full_width ||
            plan->source_y + plan->destination_height > full_height) return 0;
        const uint64_t step_x = ((uint64_t)(unsigned int)source_width << 6) /
                                (unsigned int)full_width;
        const uint64_t step_y = ((uint64_t)(unsigned int)source_height << 6) /
                                (unsigned int)full_height;
        for (int y = 0; y < plan->destination_height; ++y) {
            const uint64_t source_y = (step_y / 2u +
                (uint64_t)(plan->source_y + y) * step_y) >> 6;
            if (source_y >= (unsigned int)source_height) return 0;
            for (int x = 0; x < plan->destination_width; ++x) {
                const int scaled_x = plan->flip_horizontal
                    ? full_width - 1 - (plan->source_x + x)
                    : plan->source_x + x;
                const uint64_t source_x_flipped = (step_x / 2u +
                    (uint64_t)(unsigned int)scaled_x * step_x) >> 6;
                const uint8_t source_color = source_pixels[
                    (size_t)source_y * (size_t)source_width +
                    (size_t)source_x_flipped];
                const uint8_t color = expected_scale == 20u
                    ? k_f20_g0214_d2_palette[source_color & 15u]
                    : k_f20_g0213_d3_palette[source_color & 15u];
                if (color == F20_C10_TRANSPARENT) continue;
                framebuffer[(size_t)(plan->destination_y + y) *
                    (size_t)framebuffer_width +
                    (size_t)(plan->destination_x + x)] = color;
                changed = 1;
            }
        }
    }
    return changed;
}

int dm1_v1_fmtowns_f0115_d3c_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels, int source_width, int source_height,
    uint8_t *framebuffer, int framebuffer_width, int framebuffer_height)
{
    return plan && plan->relative_forward == 3 &&
        dm1_v1_fmtowns_f0115_center_item_blit(plan, source_pixels,
            source_width, source_height, framebuffer, framebuffer_width,
            framebuffer_height);
}

int dm1_v1_fmtowns_f0115_d3c_apple_item_plan(
    unsigned int object_info_index, int relative_cell,
    unsigned int object_shift_index, int source_width, int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan)
{
    return object_info_index == 156u && dm1_v1_fmtowns_f0115_d3c_item_plan(
        object_info_index, relative_cell, object_shift_index, source_width,
        source_height, out_plan);
}

int dm1_v1_fmtowns_f0115_d3c_apple_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan, const uint8_t *source_pixels,
    int source_width, int source_height, uint8_t *framebuffer,
    int framebuffer_width, int framebuffer_height)
{
    return plan && plan->object_info_index == 156u &&
        dm1_v1_fmtowns_f0115_d3c_item_blit(plan, source_pixels, source_width,
            source_height, framebuffer, framebuffer_width, framebuffer_height);
}
