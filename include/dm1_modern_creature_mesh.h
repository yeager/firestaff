#ifndef DM1_MODERN_CREATURE_MESH_H
#define DM1_MODERN_CREATURE_MESH_H
#include <stdint.h>

#define DM1_MODERN_CREATURE_TYPES 27
#define DM1_MODERN_CREATURE_MAX_VERTICES 4096u
#define DM1_MODERN_CREATURE_MAX_INDICES 16384u
#define DM1_MODERN_CREATURE_MATERIALS 4

typedef struct DM1ModernCreatureVertex {
    float x,y,z,nx,ny,nz,u,v,roughness;
    uint8_t material;
} DM1ModernCreatureVertex;
typedef struct DM1ModernCreatureMesh {
    unsigned vertexCount,indexCount;
    DM1ModernCreatureVertex vertices[DM1_MODERN_CREATURE_MAX_VERTICES];
    uint16_t indices[DM1_MODERN_CREATURE_MAX_INDICES];
    float shearX,shearZ; /* Imported corner normals follow the fitted pose. */
} DM1ModernCreatureMesh;
typedef struct DM1ModernCreatureMaterial {
    float baseColor[3],roughness,metallic,emissive[3];
} DM1ModernCreatureMaterial;

/* Static imported surfaces have independent corner indices. A UV seam
 * can reuse a position without mixing normals or atlas coordinates. */
typedef struct DM1ModernCreatureSurface {
    float u,v,roughness,metallic,baseColor[3],normal[3];
} DM1ModernCreatureSurface;
typedef struct DM1ModernCreatureImport {
    const DM1ModernCreatureMesh *rest;
    const DM1ModernCreatureMaterial *materials;
    const DM1ModernCreatureSurface *surfaces;
    const uint16_t *corners;
    unsigned materialCount,surfaceCount;
} DM1ModernCreatureImport;
const DM1ModernCreatureImport *dm1_modern_creature_import(int type);

/* PC34 creature IDs 0..26. Local coordinates are Y-up, +Z forward,
 * ground at Y=0, nominal height 1.8. Phase is in radians. All materials
 * contain linear RGB. A failed build leaves an empty mesh. */
int dm1_modern_creature_mesh_build(int type,float phase,DM1ModernCreatureMesh *out);
/* Attack is a source-driven normalized strike amount, clamped to 0..1.
 * Zero produces exactly the ordinary gait mesh. */
int dm1_modern_creature_mesh_build_pose(int type,float phase,float attack,
    DM1ModernCreatureMesh *out);
int dm1_modern_creature_material(int type,int material,DM1ModernCreatureMaterial *out);
const char *dm1_modern_creature_name(int type);
#endif
