#ifndef CSB_V22_PLATE_GREAVES_H
#define CSB_V22_PLATE_GREAVES_H

#include "csb_v22_shared_chest.h"

int csb_v22_plate_greaves_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_plate_greaves_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity);

#endif
