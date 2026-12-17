#ifndef NEXUS_V1_SCENE_PROJECT_BOUND_NODE_H
#define NEXUS_V1_SCENE_PROJECT_BOUND_NODE_H
#include "nexus_v1_scene_project_node.h"
/* Bind by validated relocated directory address. The caller authenticates the
 * source DGN and supplies the directory address for the same memory snapshot. */
int nexus_v1_scene_project_bound_node(
    const Nexus_V1_SceneTransform *node, const uint8_t *memory, size_t memory_size,
    uint32_t memory_base, uint32_t directory_address, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t depth_min, int32_t depth_max,
    int32_t scale_x, int32_t scale_y, int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);
#endif
