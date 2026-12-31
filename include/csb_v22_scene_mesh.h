#ifndef FIRESTAFF_CSB_V22_SCENE_MESH_H
#define FIRESTAFF_CSB_V22_SCENE_MESH_H

#include "csb_v22_scene_snapshot.h"

/* The stone left around an open pit. The pit shaders hold the same number. */
#define CSB_V22_PIT_INSET 0.07f
#define CSB_V22_CELL_BASE_MAX_QUADS 16
/* Each centered D1/D2/D3 down stair adds four six-faced timber beams. */
#define CSB_V22_STAIR_CELL_EXTRA_QUADS 24
#define CSB_V22_STAIR_DETAIL_EXTRA_QUADS (3 * CSB_V22_STAIR_CELL_EXTRA_QUADS)
#define CSB_V22_CELL_MAX_QUADS (CSB_V22_CELL_BASE_MAX_QUADS + CSB_V22_STAIR_CELL_EXTRA_QUADS)
#define CSB_V22_SCENE_MESH_MAX_QUADS (CSB_V22_SCENE_SNAPSHOT_CELLS * CSB_V22_CELL_BASE_MAX_QUADS)

/* The low bits of a stair square are free. This value asks for the rails of
 * the carved dungeon around the party. */
#define CSB_V22_CARVED_STAIR 3

typedef enum CSB_V22_MeshSurface {
    CSB_V22_MESH_WALL = 0,
    CSB_V22_MESH_FLOOR = 1,
    CSB_V22_MESH_CEILING = 2,
    CSB_V22_MESH_DOOR = 3,
    CSB_V22_MESH_STAIR_TREAD = 4,
    CSB_V22_MESH_STAIR_RISER = 5,
    CSB_V22_MESH_PIT_RIM = 6,
    CSB_V22_MESH_PIT_SHAFT = 7,
    CSB_V22_MESH_PIT_INVISIBLE_FLOOR = 8,
    CSB_V22_MESH_TELEPORTER_FIELD = 9,
    CSB_V22_MESH_DOOR_DESTROYED = 10,
    /* Solid Modern stair rail, using an interior timber patch. */
    CSB_V22_MESH_STAIR_TIMBER = 11
} CSB_V22_MeshSurface;

typedef struct CSB_V22_MeshVertex {
    float x, y, z;
    float u, v;
} CSB_V22_MeshVertex;

typedef struct CSB_V22_MeshQuad {
    CSB_V22_MeshVertex vertices[4];
    float normal[3];
    int source_square;
    int door_set; /* Map-selected source door set, 0 through 3. */
    int door_shadow_skip; /* 0 primary, 1 back, 2 edge. Only primary casts. */
    CSB_V22_MeshSurface surface;
} CSB_V22_MeshQuad;

typedef struct CSB_V22_SceneMesh {
    CSB_V22_MeshQuad quads[CSB_V22_SCENE_MESH_MAX_QUADS];
    int quad_count;
} CSB_V22_SceneMesh;

/* Count source-facing quads, excluding Modern-only door edges. */
int csb_v22_scene_mesh_source_quad_count(const CSB_V22_SceneMesh *mesh);

/* ReDMCSB DEFS.H wall/corridor, type-6 fake wall topology, open/closed
 * doors including destroyed state, visible/invisible pits and front/side
 * up/down stairs. */
int csb_v22_scene_mesh_build(const CSB_V22_SceneSnapshot *snapshot,
                              CSB_V22_SceneMesh *output);

#endif
