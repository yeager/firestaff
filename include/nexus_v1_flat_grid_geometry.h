#ifndef NEXUS_V1_FLAT_GRID_GEOMETRY_H
#define NEXUS_V1_FLAT_GRID_GEOMETRY_H
#include <stddef.h>
#include <stdint.h>

typedef struct { int32_t x, y, z; } Nexus_V1_GridVertex;
typedef struct { uint16_t vertex[4]; int32_t normal[3]; } Nexus_V1_GridFace;

/* Generate the flat, zero-height title grid geometry in source cell order.
 * Each cell emits four vertices and one face. Face material and command
 * state are separate. The rectangle must have all four corner cells inside
 * the 64x64 grid. The caller authenticates the DGN. Failure leaves outputs
 * unchanged. */
int nexus_v1_flat_grid_geometry(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vertex_capacity,
    Nexus_V1_GridFace *faces, size_t face_capacity);
#endif
