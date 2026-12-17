#ifndef NEXUS_V1_SCENE_VIEW_H
#define NEXUS_V1_SCENE_VIEW_H
#include "nexus_v1_scene_camera.h"
#include "nexus_v1_scene_node.h"

/* Compose the camera and scene hierarchies in the same order as the
 * SH-2 matrix builder. Output matrices are in camera space. The caller
 * supplies both initial DMA matrices and the immutable scene memory.
 * A NULL output with zero capacity queries the node count. Output is
 * unchanged on failure. No visibility or draw permission is inferred. */
int nexus_v1_scene_view_transforms(
    const Nexus_V1_SceneCamera *camera, const int32_t camera_parent[12],
    const uint8_t *memory, size_t memory_size, uint32_t base, uint32_t root,
    const uint8_t *dm_bin, size_t dm_size, const int32_t scene_parent[12],
    Nexus_V1_SceneTransform *output, size_t capacity, size_t *count);
#endif
