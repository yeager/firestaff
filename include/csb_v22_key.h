#ifndef CSB_V22_KEY_H
#define CSB_V22_KEY_H

#include "csb_v22_shared_chest.h"

int csb_v22_key_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_key_textures(int gold, const uint8_t palette[16][3],
                         uint8_t *color, uint8_t *detail, size_t capacity);
#endif
