#ifndef FIRESTAFF_CSB_V22_TRIPO_GOLEM_H
#define FIRESTAFF_CSB_V22_TRIPO_GOLEM_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_TRIPO_GOLEM_TEXTURE_WIDTH 576
#define CSB_V22_TRIPO_GOLEM_TEXTURE_HEIGHT 384
#define CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES \
    (CSB_V22_TRIPO_GOLEM_TEXTURE_WIDTH * CSB_V22_TRIPO_GOLEM_TEXTURE_HEIGHT * 4)

/* The Tripo model is expanded once per direction and pose. Each vertex
 * contains position, UV and normal, in the common actor packet layout. */
const uint8_t *csb_v22_tripo_golem_pbr(void);
int csb_v22_tripo_golem_vertex_count(void);
int csb_v22_tripo_golem_build(int direction_delta, int attacking,
                              float *vertices, size_t float_capacity);
int csb_v22_tripo_golem_texture(const uint8_t palette[16][3],
                                uint8_t *rgba, size_t capacity);
int csb_v22_tripo_golem_place(const float *local, int vertex_count,
                              float x, float z, float *world,
                              size_t float_capacity);

#endif
