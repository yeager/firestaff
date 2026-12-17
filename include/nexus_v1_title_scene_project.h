#ifndef NEXUS_V1_TITLE_SCENE_PROJECT_H
#define NEXUS_V1_TITLE_SCENE_PROJECT_H
#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_title_scene_transforms.h"
#include "nexus_v1_scene_project_node.h"

/* Project a retail-owned title node from its source placement and mesh.
 * The caller supplies the parent matrix and projection state. Built-in grid
 * nodes require generated geometry and are rejected by this entry point.
 * Scratch buffers may change on failure. The receipt changes only on success. */
int nexus_v1_title_scene_project_node(const Nexus_V1_TitleSceneNode *node,
    const int32_t parent[12], const uint8_t *dm_bin, size_t dm_size,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t depth_min, int32_t depth_max,
    int32_t scale_x, int32_t scale_y, int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);
/* Project a retail node using its already composed camera-space matrix.
 * Built-in nodes remain the responsibility of the generated geometry path. */
int nexus_v1_title_scene_project_transformed(const Nexus_V1_TitleSceneTransform *node,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t depth_min, int32_t depth_max,
    int32_t scale_x, int32_t scale_y, int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);
#endif
