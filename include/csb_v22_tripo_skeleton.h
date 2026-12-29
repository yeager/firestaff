#ifndef FIRESTAFF_CSB_V22_TRIPO_SKELETON_H
#define FIRESTAFF_CSB_V22_TRIPO_SKELETON_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_TRIPO_TEXTURE_BYTES (144 * 96 * 4)

/* The four fitted CSB views use the same normalized UV bands. */
#define CSB_V22_SKELETON_SURFACE_WIDTH 576
#define CSB_V22_SKELETON_SURFACE_HEIGHT 384
#define CSB_V22_SKELETON_SURFACE_BYTES \
    (CSB_V22_SKELETON_SURFACE_WIDTH * CSB_V22_SKELETON_SURFACE_HEIGHT * 4)

/* The Tripo model is expanded once per direction and pose. Each vertex
 * contains position, UV and normal, in the common actor packet layout. */
int csb_v22_tripo_skeleton_vertex_count(void);
int csb_v22_tripo_skeleton_build(int direction_delta, int attacking,
                                 float *vertices, size_t float_capacity);
int csb_v22_tripo_skeleton_texture(const uint8_t palette[16][3],
                                   uint8_t *rgba, size_t capacity);
/* CSB-specific palette and procedural PBR adaptation of the Skeleton
 * study's aged ivory, recessed joints, chestnut shield and honed steel. */
int csb_v22_skeleton_surface(const uint8_t palette[16][3],
                              uint8_t *albedo, uint8_t *detail, size_t capacity);
int csb_v22_tripo_skeleton_place(const float *local, int vertex_count,
                                 float x, float z, float *world,
                                 size_t float_capacity);

#endif
