#ifndef FIRESTAFF_CSB_V22_TRIPO_GOLEM_H
#define FIRESTAFF_CSB_V22_TRIPO_GOLEM_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_TRIPO_GOLEM_TEXTURE_WIDTH 576
#define CSB_V22_TRIPO_GOLEM_TEXTURE_HEIGHT 384
#define CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES \
    (CSB_V22_TRIPO_GOLEM_TEXTURE_WIDTH * CSB_V22_TRIPO_GOLEM_TEXTURE_HEIGHT * 4)

/* The Tripo model is expanded once per direction and pose. Each vertex
 * contains position, UV and normal, in the common actor packet layout.
 * G609 uses the UV slot for rest XY + (0.5, 0.01). G610 and G612
 * use it for rest YZ + (0.01, 0.5).
 * This keeps the stone projections attached to the posed surface. */
const uint8_t *csb_v22_tripo_golem_pbr(void);
int csb_v22_tripo_golem_vertex_count(void);
/* Build a seam-aware index map into the expanded pose. Both arrays have
 * capacity entries (at least vertex_count). Returns the unique count or 0. */
int csb_v22_tripo_golem_index_map(uint16_t *indices, uint16_t *representatives,
                                size_t capacity);
int csb_v22_tripo_golem_build(int direction_delta, int attacking,
                              float *vertices, size_t float_capacity);
int csb_v22_tripo_golem_texture(const uint8_t palette[16][3],
                                uint8_t *rgba, size_t capacity);
int csb_v22_tripo_golem_place(const float *local, int vertex_count,
                              float x, float z, float *world,
                              size_t float_capacity);
/* Skin a complete source-built C09 packet in place, using XYZ, UV, normal
 * XYZ and a world-space ground anchor. State is idle 0, walk 1, attack 2;
 * locomotion is in [0,1]. Returns 1 on success, 0 for an unrecognized
 * packet and -1 for invalid arguments. Failures leave the packet untouched. */
int csb_v22_tripo_golem_skin(float *vertices, size_t count, const float origin[3],
    int direction_delta, int state, float locomotion, uint32_t tick);

#endif
