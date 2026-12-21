#ifndef NEXUS_V1_SCENE_PROJECTION_WORKSPACE_H
#define NEXUS_V1_SCENE_PROJECTION_WORKSPACE_H

#include "nexus_v1_scene_project_node.h"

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

#endif
