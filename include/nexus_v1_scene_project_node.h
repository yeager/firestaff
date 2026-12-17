#ifndef NEXUS_V1_SCENE_PROJECT_NODE_H
#define NEXUS_V1_SCENE_PROJECT_NODE_H

#include "nexus_v1_scene_node.h"
#include "nexus_v1_scene_project_mesh.h"

typedef struct {
    Nexus_V1_DgnStructure3Vector *vertices, *normals;
    Nexus_V1_DgnStructure3Face *faces;
    int vertex_capacity, face_capacity, normal_capacity;
    Nexus_V1_DgnStructure3Vector *camera;
    uint16_t (*screen)[2];
    unsigned *masks;
    size_t projected_vertex_capacity;
    uint32_t *flags;
    size_t projected_face_capacity;
} Nexus_V1_SceneNodeProjectionBuffers;

/* Project a retail mesh directly from its source directory entry. The level
 * must have been loaded from this DGN; extraction checks the payload hash.
 * No captured Saturn mesh or node memory is required. The caller supplies
 * the camera-space matrix and projection state for the source instance.
 * Scratch buffers may change on failure; the receipt is written on success. */
int nexus_v1_scene_project_entry(
    int entry_index, const int32_t matrix[12], const Nexus_V1_Level *level,
    const uint8_t *dgn, int dgn_size, const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);

/* Bind one camera-space scene node to a unique extracted retail mesh.
 * The transform must come from scene_view for this memory snapshot.
 * Source scratch may be overwritten on failure. Projected outputs and
 * the receipt remain unchanged on failure. Workspaces follow project_mesh's
 * in/out contract. A successful result grants no material or draw permission. */
int nexus_v1_scene_project_node(
    const Nexus_V1_SceneTransform *node, const uint8_t *memory, size_t memory_size,
    uint32_t memory_base, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t depth_min, int32_t depth_max,
    int32_t scale_x, int32_t scale_y, int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);
#endif
