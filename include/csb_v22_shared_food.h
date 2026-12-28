#ifndef CSB_V22_SHARED_FOOD_H
#define CSB_V22_SHARED_FOOD_H

#include "csb_v22_shared_chest.h"

/* F31 junk subtypes 29..36 are the eight food objects. */
int csb_v22_shared_food_build(int subtype, float *vertices, size_t capacity,
                              int *vertex_count);
/* F31 F0115's smallest floor and projectile scale. */
int csb_v22_food_uses_distant_model(int subtype, int depth, int view_cell);
int csb_v22_distant_food_build(int subtype, float *vertices, size_t capacity, int *vertex_count);
int csb_v22_shared_food_textures(int subtype, const uint8_t palette[16][3],
                                 uint8_t *color, uint8_t *detail,
                                 size_t capacity);
#endif
