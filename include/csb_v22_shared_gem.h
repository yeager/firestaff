#ifndef CSB_V22_SHARED_GEM_H
#define CSB_V22_SHARED_GEM_H

#include "csb_v22_shared_chest.h"

/* CSB junk subtypes 26..28 are the blue, orange and green gems. */
int csb_v22_shared_gem_build(int subtype, float *vertices, size_t capacity,
                             int *vertex_count);
int csb_v22_shared_gem_textures(int subtype, const uint8_t palette[16][3],
                                uint8_t *color, uint8_t *detail,
                                size_t capacity);
#endif
