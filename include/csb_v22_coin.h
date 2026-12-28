#ifndef CSB_V22_COIN_H
#define CSB_V22_COIN_H

#include "csb_v22_shared_chest.h"

int csb_v22_coin_build(float *vertices, size_t capacity, int *vertex_count);
/* Shared radial profile above, finished F31 C10 coins below. */
int csb_v22_f31_coin_build(int subtype, float *vertices, size_t capacity,
                           int *vertex_count);
int csb_v22_coin_textures(int silver, const uint8_t palette[16][3],
                          uint8_t *color, uint8_t *detail, size_t capacity);
#endif
