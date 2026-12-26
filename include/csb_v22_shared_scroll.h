#ifndef CSB_V22_SHARED_SCROLL_H
#define CSB_V22_SHARED_SCROLL_H

#include "csb_v22_shared_chest.h"

/* A rolled parchment interpretation of F31 native graphic 500. */
int csb_v22_shared_scroll_build(float *vertices, size_t capacity,
                                 int *vertex_count);
int csb_v22_shared_scroll_textures(const uint8_t palette[16][3],
                                    uint8_t *color, uint8_t *detail,
                                    size_t capacity);
#endif
