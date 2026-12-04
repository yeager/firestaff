#ifndef DM1_V1_FMTOWNS_F0115_D0C_ITEMS_H
#define DM1_V1_FMTOWNS_F0115_D0C_ITEMS_H

#include <stddef.h>
#include <stdint.h>

typedef struct DM1_V1_FmtownsF0115D0cItemPlan {
    int valid;
    unsigned int object_info_index;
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
    int scale_ratio;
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

/* Bounded F20 D3C Apple material. ReDMCSB G0209 aspect 27 supplies native
 * bitmap 388 and first derived bitmap 56; DUNVIEW F0115 selects derived id
 * C104 + 56, scale 16/32, G0213, and C2500 zone 2502/2503. */
int dm1_v1_fmtowns_f0115_d3c_apple_item_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cItemPlan *out_plan);

int dm1_v1_fmtowns_f0115_d3c_apple_item_blit(
    const DM1_V1_FmtownsF0115D0cItemPlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height);

#endif
