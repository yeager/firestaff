#ifndef FIRESTAFF_CSB_V22_SCENE_MESH_H
#define FIRESTAFF_CSB_V22_SCENE_MESH_H

#include "csb_v22_scene_snapshot.h"

#define CSB_V22_SCENE_MESH_MAX_QUADS (CSB_V22_SCENE_SNAPSHOT_CELLS * 4)

typedef enum CSB_V22_MeshSurface {
    CSB_V22_MESH_WALL = 0,
    CSB_V22_MESH_FLOOR = 1,
    CSB_V22_MESH_CEILING = 2
} CSB_V22_MeshSurface;

typedef struct CSB_V22_MeshVertex {
    float x, y, z;
    float u, v;
} CSB_V22_MeshVertex;

typedef struct CSB_V22_MeshQuad {
    CSB_V22_MeshVertex vertices[4];
    float normal[3];
    int source_square;
    CSB_V22_MeshSurface surface;
} CSB_V22_MeshQuad;

typedef struct CSB_V22_SceneMesh {
    CSB_V22_MeshQuad quads[CSB_V22_SCENE_MESH_MAX_QUADS];
    int quad_count;
} CSB_V22_SceneMesh;

/* ReDMCSB DEFS.H elements 0 (wall) and 1 (corridor) only. Fail closed for
 * pits, stairs, doors, teleporters and fake walls until their source state
 * and geometry are implemented. Output is unchanged on failure. */
int csb_v22_scene_mesh_build(const CSB_V22_SceneSnapshot *snapshot,
                              CSB_V22_SceneMesh *output);

#endif
