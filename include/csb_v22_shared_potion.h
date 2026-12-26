#ifndef CSB_V22_SHARED_POTION_H
#define CSB_V22_SHARED_POTION_H

#include "csb_v22_shared_chest.h"

/* The F31 liquid flask families cover potion subtypes 6..20. */
int csb_v22_shared_potion_build(float *vertices, size_t capacity,
                                int *vertex_count);
/* Native 566 is the round potion for subtypes 0 through 5. */
int csb_v22_shared_round_potion_build(float *vertices, size_t capacity,
                              int *vertex_count);
int csb_v22_shared_potion_textures(int variant, const uint8_t palette[16][3],
                                   uint8_t *color, uint8_t *detail,
                                   size_t capacity);
#endif
