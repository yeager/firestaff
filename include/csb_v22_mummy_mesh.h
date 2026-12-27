#ifndef FIRESTAFF_CSB_V22_MUMMY_MESH_H
#define FIRESTAFF_CSB_V22_MUMMY_MESH_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_MUMMY_MESH_MAX_QUADS 1024

typedef struct CSB_V22_MummyMeshVertex {
    float x, y, z;
    float u, v;
} CSB_V22_MummyMeshVertex;

typedef struct CSB_V22_MummyMeshQuad {
    CSB_V22_MummyMeshVertex vertices[4];
    float normal[3];
    float corner_normals[4][3];
} CSB_V22_MummyMeshQuad;

typedef struct CSB_V22_MummyMesh {
    int quad_count;
    int smooth_normals;
    CSB_V22_MummyMeshQuad quads[CSB_V22_MUMMY_MESH_MAX_QUADS];
} CSB_V22_MummyMesh;

/* Thin silhouette extrusion from an original F31 mummy alpha image. The
 * 0.9-world-unit height and 0.12 thickness are V2.2 modelling choices.
 * Output is local to the actor origin and is published only on success. */
int csb_v22_mummy_mesh_build(
    const uint8_t *rgba, size_t rgba_size, int width, int height,
    CSB_V22_MummyMesh *output);

/* Rounded front and back surfaces for Modern creatures. The source alpha
 * remains the visibility boundary. Side walls retain the source silhouette. */
int csb_v22_creature_volume_mesh_build(
    const uint8_t *rgba, size_t rgba_size, int width, int height,
    CSB_V22_MummyMesh *output);

#endif
