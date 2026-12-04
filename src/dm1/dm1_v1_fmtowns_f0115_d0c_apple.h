#ifndef DM1_V1_FMTOWNS_F0115_D0C_APPLE_H
#define DM1_V1_FMTOWNS_F0115_D0C_APPLE_H

#include <stddef.h>
#include <stdint.h>

typedef struct DM1_V1_FmtownsF0115D0cApplePlan {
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
} DM1_V1_FmtownsF0115D0cApplePlan;

int dm1_v1_fmtowns_f0115_d0c_apple_plan(
    unsigned int object_info_index,
    int relative_cell,
    unsigned int object_shift_index,
    int source_width,
    int source_height,
    DM1_V1_FmtownsF0115D0cApplePlan *out_plan);

int dm1_v1_fmtowns_f0115_d0c_apple_blit(
    const DM1_V1_FmtownsF0115D0cApplePlan *plan,
    const uint8_t *source_pixels,
    int source_width,
    int source_height,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height);

#endif
