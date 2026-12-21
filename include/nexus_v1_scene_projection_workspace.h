#ifndef NEXUS_V1_SCENE_PROJECTION_WORKSPACE_H
#define NEXUS_V1_SCENE_PROJECTION_WORKSPACE_H

#include "nexus_v1_scene_project_node.h"
#include "nexus_v1_scene_project_bound_node.h"
#include "nexus_v1_scene_processing_pair.h"

/* Bind host projection buffers to a verified renderer node in high work RAM.
 * The node address is the renderer's processing node, which may differ from
 * the scene graph node. Load before projecting to preserve partial writes.
 * Store after projection, using its masks. Both operations validate spans
 * before changing their destination. Face indices must match on store.
 * Host buffers must be distinct from RAM and from each other. */
int nexus_v1_scene_projection_workspace_load(const uint8_t *ram, size_t size, int verified,
    uint32_t renderer_node, size_t vertices, size_t faces, Nexus_V1_SceneNodeProjectionBuffers *buffers);
int nexus_v1_scene_projection_workspace_store(uint8_t *ram, size_t size, int verified,
    uint32_t renderer_node, size_t vertices, size_t faces, const Nexus_V1_SceneNodeProjectionBuffers *buffers);

/* Project a uniquely bound source mesh into the renderer's existing workspace.
 * The caller supplies the corresponding processing node and expected counts.
 * Source memory may be the same image as renderer_ram. The directory and mesh
 * are validated against source_memory. Host scratch can change on failure.
 * Renderer RAM and the receipt change only after a successful projection. */
int nexus_v1_scene_project_bound_workspace(
    const Nexus_V1_SceneTransform *node, const uint8_t *source_memory, size_t source_size,
    uint32_t directory_address, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    uint8_t *renderer_ram, size_t renderer_size, int verified, uint32_t renderer_node,
    size_t vertices, size_t faces, const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);

/* Project using the two processing slots created for this scene node.
 * Both slots must pass the live pointer and count binding. The renderer RAM
 * contains the source mesh and the shared projection workspaces. */
int nexus_v1_scene_project_bound_pair_workspace(
    const Nexus_V1_SceneTransform *node, uint8_t *ram, size_t size, int verified,
    uint32_t first_slot, uint32_t second_slot, uint32_t directory_address,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size, const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);
#endif
