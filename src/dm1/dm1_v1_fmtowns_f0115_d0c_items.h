#ifndef DM1_V1_FMTOWNS_F0115_D0C_ITEMS_H
#define DM1_V1_FMTOWNS_F0115_D0C_ITEMS_H

#include <stddef.h>
#include <stdint.h>

typedef struct DM1_V1_FmtownsF0115D0cItemPlan {
    int valid;
    unsigned int object_info_index;
    int relative_forward;
    int relative_cell;
    int view_square_index;
    unsigned int aspect_index;
    unsigned int graphic_index;
    unsigned int zone_index;
    int viewport_y;
    int destination_x;
    int destination_y;
    int destination_width;
    int destination_height;
    int source_x;
    int source_y;
    int transparent_color;
    int scale_percent;
    int palette_map_applied;
    int flip_horizontal;
    unsigned int derived_bitmap_index;
    unsigned int flip_derived_bitmap_index;
    int scale_ratio;
    int scaled_width;
    int scaled_height;
} DM1_V1_FmtownsF0115D0cItemPlan;

int dm1_v1_fmtowns_f0115_d0c_item_mapping(
    unsigned int object_info_index,
    unsigned int *aspect_index,
    unsigned int *graphic_index,
    unsigned int *graphic_info);

int dm1_v1_fmtowns_f0115_d0c_item_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan);

int dm1_v1_fmtowns_f0115_d0c_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height);

/* Bounded F20 D3C center-cell objects. Apple, Green Box and Blue Box use
 * G0209 first-derived offsets 56/130/164 and native bitmaps 388/424/440.
 * G0209's FLIP_ON_RIGHT flag applies only to the boxes. */
int dm1_v1_fmtowns_f0115_d3c_item_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan);

int dm1_v1_fmtowns_f0115_center_item_plan(
    unsigned int object_info_index,
    int relative_forward,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan);

int dm1_v1_fmtowns_f0115_d3c_apple_item_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan);

int dm1_v1_fmtowns_f0115_d3c_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height);

int dm1_v1_fmtowns_f0115_center_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height);

int dm1_v1_fmtowns_f0115_d3c_apple_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height);

#endif
