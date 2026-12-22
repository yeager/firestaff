#ifndef FIRESTAFF_DM2_V2_SCENE_MESH_H
#define FIRESTAFF_DM2_V2_SCENE_MESH_H

#include "dm2_v2_scene_cells.h"
#include <stdint.h>

/* Geometry identity only; GDAT materials and record overlays are separate
 * owners. A consumer must not draw an unresolved cell as generic floor/wall. */
typedef enum DM2_V2_SceneMeshKind {
    DM2_V2_SCENE_MESH_WALL = 1,
    DM2_V2_SCENE_MESH_FLOOR = 2
} DM2_V2_SceneMeshKind;

typedef struct DM2_V2_SceneMeshInstance {
    DM2_V2_SceneMeshKind kind;
    int16_t source_x;
    int16_t source_y;
    uint16_t source_tile;
    /* Camera-relative world units: X right, Y up, Z forward. */
    float center[3];
    float size[3];
} DM2_V2_SceneMeshInstance;

typedef struct DM2_V2_SceneMesh {
    DM2_V2_SceneMeshInstance instances[DM2_V2_SCENE_CELL_COUNT];
    uint8_t count;
    uint16_t unresolved_mask; /* valid special tiles, one bit per source cell */
    uint16_t invalid_mask;    /* source map boundary, one bit per source cell */
    uint16_t record_overlay_unresolved_mask; /* no DB/object projection yet */
    uint32_t source_hash;
} DM2_V2_SceneMesh;

/* Converts only source type 0 (wall) and type 1 (floor). Door, pit,
 * stair, teleporter and record-dependent cells remain unresolved. */
int dm2_v2_scene_build_mesh(const DM2_V2_SceneCells *cells,
                            DM2_V2_SceneMesh *out);

#endif
