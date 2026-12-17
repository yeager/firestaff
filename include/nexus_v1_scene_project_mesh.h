#ifndef NEXUS_V1_SCENE_PROJECT_MESH_H
#define NEXUS_V1_SCENE_PROJECT_MESH_H

#include "nexus_v1_scene_face_flags.h"
#include "nexus_v1_scene_screen.h"

/* Project bounded geometry generated from source data. Counts describe
 * initialized rows, while output capacities describe the workspaces. The
 * caller owns source authentication and material state. */
int nexus_v1_scene_project_geometry(
    const Nexus_V1_DgnStructure3Vector *vertices, size_t vertex_count,
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_DgnStructure3Vector *camera, uint16_t (*screen)[2],
    unsigned *masks, size_t vertex_capacity, uint32_t *flags, size_t face_capacity);

/* Project a validated Structure3 entry and evaluate its face flags.
 * Camera vertices and screen words are in/out workspaces. Initialize them
 * with the previous SH-2 workspace contents when a vertex can be partially
 * written. Masks contain workspace bits 0..2 and screen bits 3..4.
 * Buffers must not overlap. On failure all outputs remain unchanged.
 * The result does not establish material ownership or authorize a draw. */
int nexus_v1_scene_project_mesh(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_DgnStructure3Vector *vertices, size_t vertex_count,
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_DgnStructure3Vector *camera, uint16_t (*screen)[2],
    unsigned *masks, size_t vertex_capacity, uint32_t *flags, size_t face_capacity);

#endif
