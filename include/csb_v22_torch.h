#ifndef CSB_V22_TORCH_H
#define CSB_V22_TORCH_H

#include "csb_v22_shared_chest.h"

int csb_v22_torch_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_torch_lit_build(float *vertices, size_t capacity, int *vertex_count);
/* Center of the authored flame bounds in the same local units as the mesh. */
void csb_v22_torch_flame_center(float position[3]);
int csb_v22_torch_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity);
#endif
