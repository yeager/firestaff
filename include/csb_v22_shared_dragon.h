#ifndef FIRESTAFF_CSB_V22_SHARED_DRAGON_H
#define FIRESTAFF_CSB_V22_SHARED_DRAGON_H

#include "csb_v22_actor_packet.h"
#include <stddef.h>
#include <stdint.h>

#define CSB_V22_DRAGON_TEXTURE_WIDTH 576
#define CSB_V22_DRAGON_TEXTURE_HEIGHT 384
#define CSB_V22_DRAGON_TEXTURE_BYTES \
    (CSB_V22_DRAGON_TEXTURE_WIDTH * CSB_V22_DRAGON_TEXTURE_HEIGHT * 4)

/* Reuse the shared PC34 Dragon geometry. The output is a local triangle
 * stream in the CSB scene shader's position, UV and normal layout. */
int csb_v22_shared_dragon_build(int delta, int attack, float *vertices,
                               size_t float_capacity, int *vertex_count);
int csb_v22_shared_dragon_texture(uint8_t *rgba, size_t capacity);

#endif
