#ifndef DM1_MODERN_MUMMY_MESH_H
#define DM1_MODERN_MUMMY_MESH_H

#include <stdint.h>

#define DM1_MODERN_MUMMY_MAX_VERTICES 4096u
#define DM1_MODERN_MUMMY_MAX_INDICES 16384u

typedef enum DM1ModernMummyMaterial {
    DM1_MODERN_MUMMY_BODY = 0,
    DM1_MODERN_MUMMY_BANDAGE = 1,
    DM1_MODERN_MUMMY_SHADOW = 2
} DM1ModernMummyMaterial;

typedef struct DM1ModernMummyVertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    float roughness;
    uint8_t material;
} DM1ModernMummyVertex;

typedef struct DM1ModernMummyMesh {
    unsigned vertexCount;
    unsigned indexCount;
    DM1ModernMummyVertex vertices[DM1_MODERN_MUMMY_MAX_VERTICES];
    uint16_t indices[DM1_MODERN_MUMMY_MAX_INDICES];
} DM1ModernMummyMesh;

/* Procedural V2.2 art in local world units: Y up, ground at Y=0, front +Z.
 * Height is 1.8, shoulders approximately +/-0.3 X, and the actor origin is
 * centered between the feet. Indices form outward-facing triangles. The
 * caller owns the actor-to-world transform and material palette. */
int dm1_modern_mummy_mesh_build(DM1ModernMummyMesh *output);

#endif
