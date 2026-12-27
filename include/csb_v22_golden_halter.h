#ifndef CSB_V22_GOLDEN_HALTER_H
#define CSB_V22_GOLDEN_HALTER_H

#include "csb_v22_shared_chest.h"

int csb_v22_golden_halter_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_golden_halter_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity);

#endif
